------------------------------------------------------------------------
-- base.lua (ion)
--
-- Copyright © 2026-2027 elmerucr. All rights reserved.
------------------------------------------------------------------------

-- This is a somewhat artificial way to init a few sprites
-- local font_cbm_8x8 = 0
-- local font_4x8 = 1
-- local hero = 2

local looping, finished, booting = true, false, false
local message                                   -- last cart error, shown until the next reset

local DURATION   = 120                          -- frames max of 2.0s
local FADE_START = 60                           -- logo starts fading here
local age        = DURATION                     -- inactive until bolt_reset()

-- a good cartridge skips straight to the fade, so it boots after 60 frames
function on_cart_inserted()
  looping, message, age = false, nil, FADE_START
end

-- 0x87 up to frame 59, then down to 0x80 at frame 119, then not displayed
local function logo_draw(frame)
  local fading = not looping and frame >= FADE_START
  if fading and frame >= DURATION then return end
  local shade = 7
  if fading then
    shade = 7 - (frame - FADE_START) * 8 // (DURATION - FADE_START)
  end
  text(140, 109, "I O N", 0x80 + shade)
end

function on_cart_error(msg)                     -- back to looping, also if a fade was under way
  looping, finished, booting, message = true, false, false, msg
end

-- centered, word wrapped, last line at y = 164
local function message_draw(msg)
  local lines, line = {}, ""
  for word in msg:gmatch("%S+") do
    if line ~= "" and #line + 1 + #word > 38 then
      lines[#lines + 1], line = line, ""
    end
    line = line == "" and word or line .. " " .. word
    while #line > 38 do                         -- a single very long word
      lines[#lines + 1], line = line:sub(1, 38), line:sub(39)
    end
  end
  if line ~= "" then lines[#lines + 1] = line end

  local count = math.min(#lines, 4)             -- stay below the logo
  for i = 1, count do
    text((320 - 8 * #lines[i]) // 2, 164 - 10 * (count - i), lines[i], 0xca)
  end
end

function tick()

  clear(0x01)

  local frame = age                             -- bolt_draw() advances age
  bolt_draw()
  logo_draw(frame)

  if message then message_draw(message) end

  if finished and not booting then
    booting = true
    cart_boot()                                 -- C++ records a request and acts at the top of the next frame
  end

end

-- bolt_reset() : start or reset the effect
-- bolt_draw()  : call once per frame (60 FPS), after clearing the screen
local X0, X1, Y0   = 128, 191, 90
local MAX_AMP      = 32
local DARK, LEVELS = 0x80, 15
local PULSE        = 8               -- frames per pulse (7.5 Hz)
local HOLD         = 6               -- frames per wave shape (10 Hz)
local LOOP_FRAMES  = 4 * HOLD        -- idle loop: 4 shapes, 3 pulses
local TAU          = 2 * math.pi

-- amp: pixels, cycles: waves across span, a new random shape every HOLD frames
local SHAPES = {
  { amp = 12, cycles = 1.0, level = 1.00 },
  { amp =  9, cycles = 1.5, level = 0.75 },
  { amp =  6, cycles = 2.5, level = 0.55 },
  { amp =  3, cycles = 3.5, level = 0.40 },
}

local shape = {}                     -- held y positions per wave

function bolt_reset()
  age = 0
end

-- pick new y positions for all main waves
local function new_shape(size)
  for i, w in ipairs(SHAPES) do
    local phase = math.random() * TAU
    shape[i] = {}
    for x = X0, X1 do
      local u   = (x - X0) / (X1 - X0)
      local env = math.sin(math.pi * u)                 -- pins both ends
      local off = w.amp * math.sin(TAU * w.cycles * u + phase)
      off = (off + (math.random() - 0.5) * 3) * env * size
      off = math.max(-MAX_AMP, math.min(MAX_AMP, off))
      shape[i][x] = math.floor(Y0 + off + 0.5)
    end
  end
end

-- keep only the brightest value where lines overlap
local function plot(x, y, level, pix)
  local key = y * 1024 + x
  if level > (pix[key] or 0) then pix[key] = level end
end

function bolt_draw()
  if age >= DURATION then return end

  local life  = 1 - age / DURATION                      -- 1 -> 0
  local pulse = 0.75 + 0.25 * math.cos(age * TAU / PULSE)
  local pix   = {}

  if age % HOLD == 0 or not shape[1] then
    new_shape(0.4 + 0.6 * life)                         -- shrinks as it fades
  end

  for i, w in ipairs(SHAPES) do
    local prev
    for x = X0, X1 do
      local y = shape[i][x]

      plot(x, y, w.level * pulse, pix)
      if prev then                                      -- close vertical gaps
        local step = y > prev and 1 or -1
        for gy = prev + step, y - step, step do
          plot(x, gy, w.level * pulse * 0.7, pix)
        end
      end
      prev = y
    end
  end

  -- random sparks
  for _ = 1, math.floor(6 * life) do
    local x = math.random(X0 + 1, X1 - 1)
    local reach = math.floor(MAX_AMP * math.sin(math.pi * (x - X0) / (X1 - X0)))
    plot(x, Y0 + math.random(-reach, reach), 0.5 + 0.5 * math.random(), pix)
  end

  for key, level in pairs(pix) do
    local shade = math.floor(level * life * LEVELS + 0.5)
    if shade > 0 then
      pset(key % 1024, math.floor(key / 1024), DARK + shade)
    end
  end

  age = age + 1

  if looping then
    if age >= LOOP_FRAMES then age = 0 end
  elseif age >= DURATION then
    finished = true
  end

end

bolt_reset()
