-- Runs inside MAME (started by compare.py): presses the same buttons as run_board, then saves the picture.
local out, frames = os.getenv("ARC_OUT"), tonumber(os.getenv("ARC_FRAMES"))
local names = {
  {"P1 Up"}, {"P1 Down"}, {"P1 Left"}, {"P1 Right"}, {"P1 Button 1"}, {"P1 Button 2"},
  {"1 Player Start"}, {"Coin 1"}, {"2 Players Start"}}
local override = os.getenv("ARC_KEYS")  -- For a board whose buttons are not the usual ones: nine names, | between
if override then
  local i = 1
  for name in (override .. "|"):gmatch("(.-)|") do names[i] = {name}; i = i + 1 end
end
local fields = {}
for i, list in ipairs(names) do
  fields[i] = {}
  for _, port in pairs(manager.machine.ioport.ports) do
    for name, field in pairs(port.fields) do
      if name == list[1] or name == list[1] .. " (Cocktail)" and false then table.insert(fields[i], field) end
    end
  end
end
local n = 0
local function each_frame()
  if n < 0 then return end
  if n == frames then
    local screen
    for _, s in pairs(manager.machine.screens) do screen = s end
    local pixels, w, h = screen:pixels()
    local f = io.open(out .. ".argb", "wb")
    f:write(string.pack("<I4I4", w, h), pixels)
    f:close()
    local region = manager.machine.memory.regions[":maincpu"]
    f = io.open(out .. ".cpu", "wb")
    for a = 0, region.size - 1 do f:write(string.char(region:read_u8(a))) end
    f:close()
    if os.getenv("ARC_SNAP") then manager.machine.video:snapshot() end  -- As the player sees it, turned upright
    n = -1
    manager.machine:exit()
    return
  end
  for i, list in ipairs(fields) do
    for _, field in ipairs(list) do field:set_value((n // 8 == i - 1) and 1 or 0) end
  end
  n = n + 1
end
arc_subscription = emu.add_machine_frame_notifier(each_frame)
