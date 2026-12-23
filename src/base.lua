-- This is a somewhat artificial way to init a few sprites
font_cbm_8x8 = 0
font_4x8 = 1
hero = 2

-- The name "TICK" is inspired by the standard callback functions
-- of TIC-80
function TICK()
  draw_zap()
  text(132, 109, "I  O  N", 0x87)
end

-- Electricity wave between (...,...) and (...,...)
-- zap()      : start (or restart) the effect
-- draw_zap() : call once per frame (60 FPS), after clearing the screen

local X0, X1, Y0   = 124, 195, 90

-- Electricity wave between (150,90) and (170,90)
-- zap()      : start (or restart) the effect
-- draw_zap() : call once per frame (60 FPS), after clearing the screen
local MAX_AMP      = 42
local DARK, LEVELS = 0x80, 15        -- colors 0xa0 .. 0xaf
local DURATION     = 120              -- frames 2.0s
local PULSE        = 8               -- frames per pulse (7.5 Hz)
local HOLD         = 6                 -- frames per wave shape (10 Hz)
local TAU          = 2 * math.pi

-- amp: pixels, cycles: waves across span, a new random shape every HOLD frames
local SHAPES = {
  { amp = 12, cycles = 1.0, level = 1.00 },
  { amp =  9, cycles = 1.5, level = 0.75 },
  { amp =  6, cycles = 2.5, level = 0.55 },
  { amp =  3, cycles = 3.5, level = 0.40 },
}

local age = DURATION                 -- inactive until zap()
local shape = {}                     -- held y positions per wave

function zap()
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

function draw_zap()
  if age >= DURATION then return end

  local life  = 1 - age / DURATION                      -- 1 -> 0
  local pulse = 0.75 + 0.25 * math.cos(age * TAU / PULSE)
  local pix   = {}

  -- keep only the brightest value where lines overlap
  local function plot(x, y, level)
    local key = y * 1024 + x
    if level > (pix[key] or 0) then pix[key] = level end
  end

  if age % HOLD == 0 then
    new_shape(0.4 + 0.6 * life)                         -- shrinks as it fades
  end

  for i, w in ipairs(SHAPES) do
    local prev
    for x = X0, X1 do
      local y = shape[i][x]

      plot(x, y, w.level * pulse)
      if prev then                                      -- close vertical gaps
        local step = y > prev and 1 or -1
        for gy = prev + step, y - step, step do
          plot(x, gy, w.level * pulse * 0.7)
        end
      end
      prev = y
    end
  end

  -- random sparks
  for _ = 1, math.floor(6 * life) do
    local x = math.random(X0 + 1, X1 - 1)
    local reach = math.floor(MAX_AMP * math.sin(math.pi * (x - X0) / (X1 - X0)))
    plot(x, Y0 + math.random(-reach, reach), 0.5 + 0.5 * math.random())
  end

  for key, level in pairs(pix) do
    local shade = math.floor(level * life * LEVELS + 0.5)
    if shade > 0 then
      pset(key % 1024, math.floor(key / 1024), DARK + shade)
    end
  end

  age = age + 1
  if age == 60 then age = 0 end
end

-- start zap
zap()
