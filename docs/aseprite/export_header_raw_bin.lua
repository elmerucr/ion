-- export_header_raw_bin.lua
--
-- Header Byte Layout (16 bytes total):
-- Offset | Size  | Type          | Description
-- -------+-------+---------------+-------------------------------------------------
-- 0x00   | 6     | char[6]       | Magic signature in ASCII ("triton")
-- 0x06   | 2     | uint8_t[2]    | Reserved / zero padding
-- 0x08   | 2     | uint16_t (BE) | Canvas width (0-512)
-- 0x0a   | 2     | uint16_t (BE) | Canvas height (0-512)
-- 0x0c   | 1     | uint8_t       | Number of frames/tiles (0-255)
-- 0x0d   | 3     | uint8_t[3]    | Reserved / zero padding
-- 0x10   | n*w*h | uint8_t[]     | Contiguous strip of 8-bit indexed pixels (row-major)

local sprite = app.activeSprite
if not sprite then
  return app.alert("No active sprite open.")
end

if sprite.colorMode ~= ColorMode.INDEXED then
  return app.alert("Error: Sprite must be in Indexed color mode (8-bit).")
end

local width = sprite.width
local height = sprite.height
local frameCount = #sprite.frames

if width > 512 or height > 512 then
  return app.alert(string.format(
    "Error: Dimensions exceed max (512). Got width=%d, height=%d.",
    width, height
  ))
end

if frameCount > 255 then
  return app.alert(string.format(
    "Error: Frame count exceeds uint8_t max (255). Got frames=%d.",
    frameCount
  ))
end

local palette = sprite.palettes[1]
if palette and #palette < 256 then
  local choice = app.alert{
    title = "Palette Warning",
    text = string.format("Warning: Palette only has %d entries (expected 256). Export anyway?", #palette),
    buttons = { "Export Anyway", "Cancel" }
  }
  if choice ~= 1 then return end
end

local dlg = Dialog("Export Triton Strip Binary")
dlg:file{ id="filepath", label="Save As:", save=true, filetypes={"bin", "raw"} }
dlg:button{ id="ok", text="Export", focus=true }
dlg:button{ id="cancel", text="Cancel" }
dlg:show()

if not dlg.data.ok or dlg.data.filepath == "" then return end

local file, err = io.open(dlg.data.filepath, "wb")
if not file then
  return app.alert("Failed to open file: " .. tostring(err))
end

-- 16-byte header:
--   0x00..0x05: "triton" (6 bytes)
--   0x06..0x07: zero padding (2 bytes)
--   0x08..0x09: big-endian uint16 width (2 bytes)
--   0x0a..0x0b: big-endian uint16 height (2 bytes)
--   0x0c:       uint8 frame count (1 byte)
--   0x0d..0x0f: zero padding (3 bytes)
local header = "triton\0\0" .. string.pack(">I2I2B", width, height, frameCount) .. "\0\0\0"
local chunks = { header }

for _, frame in ipairs(sprite.frames) do
  local img = Image(sprite.spec)
  img:drawSprite(sprite, frame)

  for y = 0, height - 1 do
    for x = 0, width - 1 do
      local idx = img:getPixel(x, y) & 0xFF
      table.insert(chunks, string.char(idx))
    end
  end
end

local output = table.concat(chunks)
file:write(output)
file:close()

app.alert(string.format(
  "Exported %d bytes (%d frames of %dx%d).",
  #output, frameCount, width, height
))