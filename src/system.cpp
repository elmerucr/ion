// ---------------------------------------------------------------------
// system.cpp (ion)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#include <algorithm>
#include <cmath>
#include <iostream>
#include <thread>
#include "system.hpp"
#include "fonts.hpp"
#include "host.hpp"
#include "hud.hpp"
#include "proton.hpp"
#include "rca.hpp"
#include "stats.hpp"
#include "storage.hpp"
#include "terminal.hpp"
#include "vdc.hpp"

constexpr uint8_t hero_data[] = {
    #embed "hero.bin"
};

// Initializes virtual RAM with `RAM_SIZE` zero-initialized bytes.
system_t::system_t() : ram (RAM_SIZE, 0)
{
	system_start_time = std::chrono::steady_clock::now();

	//printf("puncgh %i.%i (C)2026-%i elmerucr\n",
	msg("%s %s.%s (C)%s elmerucr\n",
        APP_NAME,
	    APP_YEAR,
	    APP_DATE,
	    APP_YEAR
	);

    host = new host_t(this);
    hud = new hud_t(this);
    proton = new proton_t(this);
	sound = new sound_ic(this);
    storage = new storage_t(this);
    vdc = new vdc_t(ram.data());
	stats = new stats_t(this);
}

system_t::~system_t()
{
    delete stats;
    delete vdc;
    delete storage;
    delete sound;
    delete proton;
    if (hud) {
        delete hud;
        hud = nullptr;
    }
    delete host;

	msg("[%s] %.2f seconds running time\n", APP_NAME, (double)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - system_start_time).count() / 1000);
}

void system_t::reset()
{
    msg("[system] reset\n");

    // reset ram
    std::ranges::fill(ram, 0);
    alloc_ptr = RAM_HEAP_START;

    // setup sprite pool
    sprite_pool = {};
    next_sprite = 0;

    font_cbm_8x8 = sprite_get_handle();
    storage->load_sprite(sprite_pool[font_cbm_8x8], font_cbm_8x8_data);
    vdc->set_font(sprite_pool[font_cbm_8x8]);

    font_4x8 = sprite_get_handle();
    storage->load_sprite(sprite_pool[font_4x8], font_4x8_data);
    //vdc->set_font(sprite_pool[font_4x8]);

    hero = sprite_get_handle();
    storage->load_sprite(sprite_pool[hero], hero_data);
    sprite_pool[hero].dst_x = 160 - 5;
    sprite_pool[hero].dst_y = 149;


    // reset sound
    sound->reset();
    for (int i=0x80; i<0x88; i++) {
        sound->io_write_byte(i, 0x7f); // setting mixing registers
    }
    // chime sound / temp hack
    sound->io_write_byte(0x1b, 21);      // volume and filter
    sound->io_write_byte(0x00, 0x0e);    // freq 0x0ea2
    sound->io_write_byte(0x01, 0xa2);
    sound->io_write_byte(0x05, 9);       //
    sound->io_write_byte(0x06, 0);       //
    sound->io_write_byte(0x04, 33);      // gate open,


    // timers
    timers[0].stop();
    timers[1].stop();
    timers[2].stop();
    timers[3].stop();


    // proton (lua scripting)
    constexpr char lua_base[] = {
        #embed "base.lua"
        , '\0'
    };
    proton->reset();
    proton->run_string(lua_base);
}

void system_t::request_insert(const char *path)
{
    if (!path || *path == '\0') {
        return;
    }
    cart_path = path;
    insert_pending = true;
}

// A reset always restarts the bolt. A drop only does so when a cartridge is
// running, otherwise the bolt just continues from where it is.
void system_t::handle_pending_requests()
{
    if (cold_reset_pending) {
        cold_reset();
        return;
    }

    if (!reset_pending && !insert_pending) {
        return;
    }

    if (reset_pending || cart_running) {
        boot_pending = false;
        cart_running = false;
        cart_failure.clear();
        storage->unmount();
        reset();
    }

    reset_pending = false;
    insert_pending = false;

    if (!cart_path.empty()) {
        insert_cart();
    }
}

// Back to the state at startup. Host display settings are left alone.
void system_t::cold_reset()
{
    cold_reset_pending = false;
    reset_pending = false;
    insert_pending = false;
    boot_pending = false;
    cart_running = false;
    cart_failure.clear();
    cart_path.clear();

    // recreate everything that keeps state of its own
    delete storage;                 // unmounts
    hud->console->clear();
    storage = new storage_t(this);

    delete sound;
    sound = new sound_ic(this);

    delete vdc;
    vdc = new vdc_t(ram.data());

    for (auto &timer : timers) {
        timer = ion_timer{};
    }

    reset();                        // RAM, sprites and Lua
}

// Check the cartridge right away. Only a good one lets the bolt finish.
void system_t::insert_cart()
{
    std::vector<uint8_t> code;
    std::string error;

    if (!storage->mount_drop(cart_path.c_str())) {
        error = storage->error();
    } else if (!storage->read_file("main.lua", code)) {
        error = "could not read main.lua";
    } else if (!proton->check_cart(code)) {
        error = proton->error();
    }

    if (error.empty()) {
        proton->call("on_cart_inserted");   // bolt stops looping and finishes
    } else {
        boot_pending = false;
        storage->unmount();
        proton->call("on_cart_error", error.c_str());   // bolt keeps looping
    }
}

// The bolt has finished: start the cartridge
void system_t::handle_pending_boot()
{
    if (!boot_pending) {
        return;
    }
    boot_pending = false;

    std::vector<uint8_t> code;
    if (!storage->read_file("main.lua", code)) {
        eject_with_error("could not read main.lua");
    } else if (!proton->run_cart(code)) {
        eject_with_error(proton->error());
    } else {
        cart_running = true;
    }
}

void system_t::handle_cart_failure()
{
    if (cart_failure.empty()) {
        return;
    }
    const std::string message = cart_failure;
    cart_failure.clear();
    eject_with_error(message);
}

// Unmount, reset (bolt keeps looping) and show the message
void system_t::eject_with_error(const std::string &message)
{
    cart_running = false;
    storage->unmount();
    reset();
    proton->call("on_cart_error", message.c_str());
}

void system_t::run()
{
    stats->reset();
    stats->set_audio_device_ms(host->get_audio_device_ms());

	// Audio rate control (see loop below)
	const double audio_target_ms = AUDIO_BUFFER_SIZE / host->get_bytes_per_ms();
	constexpr double AUDIO_FILTER         = 0.1;	// low-pass on measured level, per frame
	constexpr double AUDIO_GAIN           = 0.02;	// correction per unit of relative level error
	constexpr double AUDIO_MAX_CORRECTION = 0.002;	// +/- 0.2% cycles per frame
	double audio_level_filtered = audio_target_ms;	// start without transient

	end_of_frame_time = std::chrono::steady_clock::now();

    running = true;

    while (running) {

        handle_cart_failure();
        handle_pending_requests();
        handle_pending_boot();

		/*
		 * Audio: Measure the audio buffer level at the start of the
		 * frame and determine audio_cycles to run. A proportional
		 * correction on a filtered level keeps the buffer near its
		 * target, while pitch and tempo change by 0.2% at most.
		 */
		const double audio_level_ms = host->get_queued_audio_ms();
		stats->set_queued_audio_ms(audio_level_ms);

		double audio_correction = 0.0;
		if (host->audio_available()) {
			audio_level_filtered += AUDIO_FILTER * (audio_level_ms - audio_level_filtered);
			const double audio_error = (audio_level_filtered - audio_target_ms) / audio_target_ms;
			audio_correction = std::clamp(-AUDIO_GAIN * audio_error, -AUDIO_MAX_CORRECTION, AUDIO_MAX_CORRECTION);
		}

		const int32_t audio_cycles = std::lround(SID_CYCLES_PER_FRAME * (1.0 + audio_correction));

        if (host->events_process_events() == QUIT_EVENT) running = false;

		// uint32_t sound_cycle_saldo = core->get_sound_cycle_saldo();
		// if (sound_cycle_saldo < audio_cycles ) {
		// 	core->sound->run(audio_cycles - sound_cycle_saldo);
		// }
        sound->run(audio_cycles);

        const bool ver_flip   = host->key_down(input_key_t::v);
        const bool hor_flip   = host->key_down(input_key_t::h);
        const bool hor_double = host->key_down(input_key_t::x);
        const bool ver_double = host->key_down(input_key_t::y);

        if (host->key_down(input_key_t::right)) sprite_pool[hero].dst_x++;
        if (host->key_down(input_key_t::left))  sprite_pool[hero].dst_x--;
        if (host->key_down(input_key_t::up)) {
            sprite_pool[hero].dst_y--;
            sprite_pool[hero].sprite_id = 1;
        }
        if (host->key_down(input_key_t::down)) {
            sprite_pool[hero].dst_y++;
            sprite_pool[hero].sprite_id = 0;
        }

        //vdc->clear(0x93);
        vdc->clear(0x01);

        // hero
        sprite_pool[hero].flip_x = hor_flip;
        sprite_pool[hero].flip_y = ver_flip;
        sprite_pool[hero].double_x = hor_double;
        sprite_pool[hero].double_y = ver_double;
        vdc->blit_sprite(sprite_pool[hero]);

        // process tick
        if (!proton->call("tick") && cart_running) {
            cart_failure = proton->error();
        }

		// Time measurement
		stats->start_idle_time();

		// If vsync is enabled, the update screen function takes more
		// time, i.e. it will return after a few milliseconds, exactly
		// when vertical refresh is done. This will avoid tearing.
		// There's no need then to let the system sleep with a
		// calculated value. But we will still have to do a time
		// measurement for estimation of idle time.
		//
		// When there's no vsync, sleep time is done manually.
		//if (host->video_vsync_disabled()) {
		if (host->video_vsync_disabled() || (stats->current_smoothed_framerate() > (FPS + 1))) {
			end_of_frame_time += std::chrono::microseconds(1000000/FPS);
			// If the next update is in the past, calculate a
			// new update moment.
			if (end_of_frame_time > std::chrono::steady_clock::now()) {
				std::this_thread::sleep_until(end_of_frame_time);
			} else {
				end_of_frame_time = std::chrono::steady_clock::now();
			}
		}

        host->video_update_screen(vdc->buffer.data());

		stats->start_core_time();

		stats->process_parameters();
    }
}

uint32_t system_t::bump(uint32_t size, uint32_t align)
{
    if (size == 0) {
        return RAM_INVALID_ADDR;
    }

    // Ensure alignment is a non-zero power of two; fall back to 1 if not.
    const uint32_t mask = (align > 0 && (align & (align - 1)) == 0) ? (align - 1) : 0;
    const uint64_t aligned_addr = (static_cast<uint64_t>(alloc_ptr) + mask) & ~static_cast<uint64_t>(mask);
    const uint64_t end_addr = aligned_addr + static_cast<uint64_t>(size);

    if (end_addr > static_cast<uint64_t>(RAM_SIZE)) {
        return RAM_INVALID_ADDR;
    }

    alloc_ptr = static_cast<uint32_t>(end_addr);

    // DEBUG INFO
    msg("[system] bump $%08x bytes at address $%08x\n", size, static_cast<uint32_t>(aligned_addr));
    // DEBUG INFO

    return static_cast<uint32_t>(aligned_addr);
}

int system_t::msg(const char *format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
    int number = vsnprintf(buffer, 1024, format, args);
    va_end(args);
    if (hud) {
        hud->console->printf("%s", buffer);
    } else {
        printf("%s", buffer);
    }
    return number;
}
