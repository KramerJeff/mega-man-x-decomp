local LOG_PATH = ""

local TARGET_SHA1 = "c65216760ba99178100a10d98457cf11496c2097"
local TASK_SCHEDULER_START_TASK = 0x0080DA
local TASK_SCHEDULER_RESUME_TASK = 0x0080E9
local WRAM_TASK_START_ADDR = 0x0032
local WRAM_TASK_SAVED_SP = 0x0034
local INDEX_8BIT_FLAG = 0x10
local SLOT_SIZE = 0x10
local BANKS = { 0x000000, 0x800000 }

local mem = emu.memType.snesDebug
local seen = {}
local out = nil

local function log_path()
  if LOG_PATH ~= "" then
    return LOG_PATH
  end
  return emu.getScriptDataFolder() .. "/db_trace.log"
end

local function rom_sha1()
  local info = emu.getRomInfo()
  if info and info.fileSha1Hash and info.fileSha1Hash ~= "" then
    return string.lower(info.fileSha1Hash)
  end
  return TARGET_SHA1
end

local function open_log()
  local path = log_path()
  out = io.open(path, "w")
  out:write("sha1 " .. rom_sha1() .. "\n")
  out:flush()
  emu.log("db_trace writing " .. path)
end

local function record(kind, pc, x, db)
  local slot = x // SLOT_SIZE
  local key = kind .. pc .. "," .. slot .. "," .. db
  if seen[key] then
    return
  end
  seen[key] = true
  out:write(string.format("%s%06X,%d,%02X\n", kind, pc, slot, db))
  out:flush()
end

local function on_start()
  local state = emu.getState()
  local x = state["cpu.x"] & 0xFF
  local target = emu.read16(WRAM_TASK_START_ADDR + x, mem)
  record("start,", (state["cpu.k"] << 16) | target, x, state["cpu.dbr"])
end

local function on_resume()
  local state = emu.getState()
  local x = state["cpu.x"] & 0xFF
  local sp = emu.read16(WRAM_TASK_SAVED_SP + x, mem)
  local p = emu.read(sp + 1, mem)
  local saved = 4
  if (p & INDEX_8BIT_FLAG) ~= 0 then
    saved = 2
  end
  local ret = emu.read16(sp + 2 + saved, mem)
  record("resume,", (state["cpu.k"] << 16) | ((ret + 1) & 0xFFFF), x, state["cpu.dbr"])
end

open_log()
for _, bank in ipairs(BANKS) do
  emu.addMemoryCallback(on_start, emu.callbackType.exec, TASK_SCHEDULER_START_TASK | bank, TASK_SCHEDULER_START_TASK | bank, emu.cpuType.snes, emu.memType.snesMemory)
  emu.addMemoryCallback(on_resume, emu.callbackType.exec, TASK_SCHEDULER_RESUME_TASK | bank, TASK_SCHEDULER_RESUME_TASK | bank, emu.cpuType.snes, emu.memType.snesMemory)
end
