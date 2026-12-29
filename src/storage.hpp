// ---------------------------------------------------------------------
// storage.hpp (ion)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#ifndef STORAGE_HPP
#define STORAGE_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

class system_t;
struct sprite_t;

/**
 * @brief File access and asset loading for the ion engine, using PhysicsFS.
 *
 * Initialises PhysicsFS on construction and shuts it down on destruction.
 * At most one dropped directory or archive is kept mounted by this class.
 *
 * PhysicsFS state is global to the process, so only one storage_t instance
 * should exist at a time.
 */
class storage_t {
private:
    system_t *sys;                  ///< Owning system, used for RAM allocation. Not owned.

    // filesystem / drop related
    bool physfs_initialized{false}; ///< True while PhysicsFS is initialised by this object.
    std::string mounted_path;       ///< Host path of the current mount, empty if none.

    /// Initialises PhysicsFS if needed. Failure is logged and leaves physfs_initialized false.
    void physfs_init_host();

    /// Unmounts the current path (if any) and deinitialises PhysicsFS. Safe to call repeatedly.
    void physfs_shutdown_host();

public:
    /**
     * @brief Constructs the storage object and initialises PhysicsFS.
     * @param system Owning system. Must outlive this object.
     */
    explicit storage_t(system_t *system);

    /// Unmounts any mounted path and shuts down PhysicsFS.
    ~storage_t();

    /**
     * @brief Mounts a host directory or archive, replacing the previous mount.
     *
     * The content is mounted read-only at the root of the virtual filesystem.
     * PhysicsFS is initialised first if necessary.
     *
     * @note The previous mount is removed before the new one is attempted, so
     *       if mounting fails, nothing remains mounted.
     *
     * @param path   Host path of the directory or archive.
     * @param is_dir Only affects the wording of log messages.
     * @return true on success; false if path is null or empty, PhysicsFS
     *         could not be initialised, or mounting failed.
     */
    bool mount_drop(const char *path, bool is_dir);

    /**
     * @brief Reads a whole file from the PhysicsFS search path.
     *
     * @param path Path inside the virtual filesystem (not a host path).
     * @param out  Receives the file contents. It is always cleared first and
     *             is left empty on failure.
     * @return true on success (including an empty file); false if path is null
     *         or empty, the file cannot be opened, its length is unknown or
     *         larger than RAM_SIZE, or it cannot be read completely.
     */
    bool read_file(const char *path, std::vector<uint8_t> &out);

    /**
     * @brief Loads a sprite from an in-memory ion sprite blob.
     *
     * Blob layout (16-byte header followed by pixel data):
     *
     * | Offset | Size | Meaning                              |
     * |--------|------|--------------------------------------|
     * | 0      | 3    | Magic "ion"                          |
     * | 3      | 5    | Not read by this function            |
     * | 8      | 2    | Frame width, big-endian              |
     * | 10     | 2    | Frame height, big-endian             |
     * | 12     | 1    | Frame count (0 means 256)            |
     * | 13     | 3    | Not read by this function            |
     * | 16     | n    | Pixel data, n = width * height * frames |
     *
     * The pixel data is copied into system RAM, in space obtained from
     * system_t::bump(). The blob can be discarded afterwards. Bytes beyond
     * the expected pixel data are ignored.
     *
     * @param sprite Filled in on success, unchanged on failure. Position,
     *               sprite_id and the flip/double flags are reset to zero or
     *               false. sprite_count holds the raw header byte, so 0 means
     *               256 frames.
     * @param blob   Header and pixel data.
     * @return true on success; false if there is no system, the header is
     *         invalid, a dimension is zero or exceeds MAX_SPRITE_WIDTH /
     *         MAX_SPRITE_HEIGHT, the pixel data is truncated, or RAM
     *         allocation fails.
     */
    bool load_sprite(sprite_t &sprite, std::span<const uint8_t> blob);

    /**
     * @brief Reads a file with read_file() and passes it to load_sprite().
     *
     * @param sprite Filled in on success, unchanged on failure.
     * @param path   Path inside the virtual filesystem.
     * @return true if both reading and loading succeed.
     */
    bool load_sprite_file(sprite_t &sprite, const char *path);
};

#endif // STORAGE_HPP
