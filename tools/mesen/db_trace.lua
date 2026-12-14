local LOG_PATH = ""

local TARGET_SHA1 = "c65216760ba99178100a10d98457cf11496c2097"
local TASK_SCHEDULER_START_TASK = 0x0080DA
local TASK_SCHEDULER_RESUME_TASK = 0x0080E9
local WRAM_TASK_START_ADDR = 0x0032
local WRAM_TASK_SAVED_SP = 0x0034
local WRAM_TASK_STACK_TOP = 0x0036
local INDEX_8BIT_FLAG = 0x10
local SLOT_SIZE = 0x10
local CHAIN_BYTES = 64
local JSR_OPCODES = { [0x20] = true, [0xFC] = true }
local JSL_OPCODE = 0x22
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

local function write_once(line)
  if seen[line] then
    return
  end
  seen[line] = true
  out:write(line .. "\n")
  out:flush()
end

local function opcode_before(bank, word, back)
  if word < 0x8000 + back then
    return nil
  end
  return emu.read((bank << 16) | (word - back), mem)
end

local function return_site(bank, word)
  return string.format("%06X", (bank << 16) | ((word + 1) & 0xFFFF))
end

local function chain(bank, first, top)
  local found = {}
  local last = math.min(top - 1, first + CHAIN_BYTES - 2)
  for at = first, last do
    local word = emu.read16(at, mem)
    if JSR_OPCODES[opcode_before(bank, word, 2)] then
      found[#found + 1] = return_site(bank, word)
    elseif at + 2 <= top then
      local far = emu.read(at + 2, mem)
      if opcode_before(far, word, 3) == JSL_OPCODE then
        found[#found + 1] = return_site(far, word)
        bank = far
      end
    end
  end
  return table.concat(found, "+")
end

local function on_start()
  local state = emu.getState()
  local x = state["cpu.x"] & 0xFF
  local target = emu.read16(WRAM_TASK_START_ADDR + x, mem)
  local pc = (state["cpu.k"] << 16) | target
  write_once(string.format("start,%06X,%d,%02X", pc, x // SLOT_SIZE, state["cpu.dbr"]))
end

local function on_resume()
  local state = emu.getState()
  local x = state["cpu.x"] & 0xFF
  local k = state["cpu.k"]
  local sp = emu.read16(WRAM_TASK_SAVED_SP + x, mem)
  local top = emu.read16(WRAM_TASK_STACK_TOP + x, mem)
  local p = emu.read(sp + 1, mem)
  local saved = 4
  if (p & INDEX_8BIT_FLAG) ~= 0 then
    saved = 2
  end
  local slot = sp + 2 + saved
  local ret = emu.read16(slot, mem)
  local pc = (k << 16) | ((ret + 1) & 0xFFFF)
  local callers = chain(k, slot + 2, top)
  write_once(string.format("resume,%06X,%d,%02X,%s", pc, x // SLOT_SIZE, state["cpu.dbr"], callers))
end

open_log()
for _, bank in ipairs(BANKS) do
  emu.addMemoryCallback(on_start, emu.callbackType.exec, TASK_SCHEDULER_START_TASK | bank, TASK_SCHEDULER_START_TASK | bank, emu.cpuType.snes, emu.memType.snesMemory)
  emu.addMemoryCallback(on_resume, emu.callbackType.exec, TASK_SCHEDULER_RESUME_TASK | bank, TASK_SCHEDULER_RESUME_TASK | bank, emu.cpuType.snes, emu.memType.snesMemory)
end
