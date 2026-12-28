local LOG_PATH = "tas_log.txt"

local out = assert(io.open(LOG_PATH, "w"))
local byte, word = memory.readbyte, memory.readword

memory.registerexec(0x008000, function() out:write("R\n") end)
memory.registerexec(0x808168, function()
  out:write("N ", byte(0x7E0B9D), "\n")
end)
memory.registerexec(0x8081DD, function()
  local pad = byte(0x7E1F48) == 0 and word(0x7E00A7) or 0
  out:write(string.format("P %04X\n", pad))
end)
memory.registerexec(0x8080A6, function()
  out:write(string.format("S %04X %02X\n", word(0x7E0BA6), byte(0x7E1F7A)))
end)
memory.registerexec(0x808121, function() out:write("C\n") end)
memory.registerexec(0x808127, function() out:write("Y\n") end)

emu.registerafter(function() out:flush() end)

snes9x.speedmode("maximum")
