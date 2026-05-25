-- SMACKOS Tape Station
-- Renoise-native approximation of resources/SMACKOS TAPE STATION.adg.
---@diagnostic disable: undefined-global

local TOOL_NAME = "SMACKOS Tape Station"

local MACROS = {
  { name = "HOT", current = 25, default = 38, note = "Input heat: drive, compression, and limiter push." },
  { name = "HEAD ALLIGN", current = 93, default = 93, note = "Head alignment smear: flanger/phaser offset and feedback." },
  { name = "TAPE SPEED", current = 78, default = 78, note = "Tape speed color: ring/frequency shift and modulation speed." },
  { name = "BIAS", current = 54, default = 54, note = "Bias tone: filter cutoff/resonance and midrange focus." },
  { name = "TAPE NOISE", current = 64, default = 98, note = "Noise amount: vinyl crackle/hiss and lo-fi texture." },
  { name = "NOISE FILTER", current = 107, default = 77, note = "Noise tone: hiss band and low-pass filtering." },
  { name = "PITCH WOBL", current = 80, default = 77, note = "Pitch wobble: slow flanger/phaser movement." },
  { name = "TAPE PHAT", current = 127, default = 127, note = "Tape thickness: compression, EQ weight, and maximizer ceiling." },
}

local DEVICE_CHAIN = {
  {
    label = "Tape Pre Filter",
    candidates = { "Filter 3", "Analog Filter", "Filter" },
    parameters = {
      { names = { "Cutoff", "Freq" }, normalized = 0.72 },
      { names = { "Resonance", "Q" }, normalized = 0.20 },
    },
  },
  {
    label = "Tape Drive",
    candidates = { "Distortion", "Cabinet Simulator", "Exciter" },
    parameters = {
      { names = { "Drive", "Amount", "Gain" }, normalized = 0.18 },
      { names = { "Wet", "Dry/Wet", "Mix" }, normalized = 0.35 },
    },
  },
  {
    label = "Tape Compression",
    candidates = { "Compressor", "Bus Compressor", "Dynamics" },
    parameters = {
      { names = { "Threshold" }, normalized = 0.58 },
      { names = { "Ratio" }, normalized = 0.26 },
      { names = { "Attack" }, normalized = 0.35 },
      { names = { "Release" }, normalized = 0.42 },
    },
  },
  {
    label = "Head Alignment Flange",
    candidates = { "Flanger" },
    parameters = {
      { names = { "Feedback" }, normalized = 0.90 },
      { names = { "Depth", "Amount" }, normalized = 0.18 },
      { names = { "Rate", "Frequency" }, normalized = 0.12 },
      { names = { "Wet", "Dry/Wet", "Mix" }, normalized = 0.28 },
    },
  },
  {
    label = "Tape Wobble Phaser",
    candidates = { "Phaser" },
    parameters = {
      { names = { "Feedback" }, normalized = 0.10 },
      { names = { "Depth", "Amount" }, normalized = 0.20 },
      { names = { "Rate", "Frequency" }, normalized = 0.09 },
      { names = { "Wet", "Dry/Wet", "Mix" }, normalized = 0.24 },
    },
  },
  {
    label = "Tape Noise",
    candidates = { "LofiMat", "LoFiMat", "Redux", "Digital Filter" },
    parameters = {
      { names = { "Noise", "Crackle", "Amount" }, normalized = 0.50 },
      { names = { "Bits", "Bit" }, normalized = 0.78 },
      { names = { "Rate", "Sample" }, normalized = 0.92 },
      { names = { "Wet", "Dry/Wet", "Mix" }, normalized = 0.18 },
    },
  },
  {
    label = "Hiss Band Filter",
    candidates = { "Filter 3", "Analog Filter", "Filter" },
    parameters = {
      { names = { "Cutoff", "Freq" }, normalized = 0.82 },
      { names = { "Resonance", "Q" }, normalized = 0.12 },
    },
  },
  {
    label = "Dark Space",
    candidates = { "Reverb" },
    parameters = {
      { names = { "Room", "Size" }, normalized = 0.72 },
      { names = { "Decay", "Time" }, normalized = 0.36 },
      { names = { "Damp", "High" }, normalized = 0.62 },
      { names = { "Wet", "Dry/Wet", "Mix" }, normalized = 0.16 },
    },
  },
  {
    label = "Tape EQ",
    candidates = { "EQ 5", "EQ 10", "Equalizer" },
    parameters = {
      { names = { "Low Gain", "Low" }, normalized = 0.54 },
      { names = { "Mid Gain", "Mid" }, normalized = 0.50 },
      { names = { "High Gain", "High" }, normalized = 0.46 },
    },
  },
  {
    label = "Tape Limiter",
    candidates = { "Maximizer", "Limiter" },
    parameters = {
      { names = { "Threshold", "Ceiling" }, normalized = 0.84 },
      { names = { "Release" }, normalized = 0.34 },
      { names = { "Input", "Gain" }, normalized = 0.56 },
    },
  },
}

local function clamp(value, minimum, maximum)
  if value < minimum then
    return minimum
  end
  if value > maximum then
    return maximum
  end
  return value
end

local function normalize_text(value)
  return tostring(value or ""):lower()
end

local function contains(haystack, needle)
  return string.find(normalize_text(haystack), normalize_text(needle), 1, true) ~= nil
end

local function device_info_path(info)
  if type(info) == "table" then
    return info.path or info[1] or ""
  end
  return tostring(info or "")
end

local function device_info_name(info)
  if type(info) == "table" then
    return info.name or info.short_name or info.path or info[1] or ""
  end
  return tostring(info or "")
end

local function resolve_device_path(track, candidates)
  for _, candidate in ipairs(candidates) do
    for _, info in ipairs(track.available_device_infos) do
      local name = device_info_name(info)
      local path = device_info_path(info)
      if contains(name, candidate) or contains(path, candidate) then
        return path
      end
    end
  end
  return nil
end

local function parameter_matches(parameter_name, candidate)
  local lowered_parameter = normalize_text(parameter_name)
  for token in string.gmatch(normalize_text(candidate), "%S+") do
    if not string.find(lowered_parameter, token, 1, true) then
      return false
    end
  end
  return true
end

local function find_parameter(device, names)
  for _, exact_name in ipairs(names) do
    for _, parameter in ipairs(device.parameters) do
      if normalize_text(parameter.name) == normalize_text(exact_name) then
        return parameter
      end
    end
  end

  for _, candidate in ipairs(names) do
    for _, parameter in ipairs(device.parameters) do
      if parameter_matches(parameter.name, candidate) then
        return parameter
      end
    end
  end

  return nil
end

local function set_parameter(parameter, normalized)
  local minimum = parameter.value_min or 0
  local maximum = parameter.value_max or 1
  local target = minimum + ((maximum - minimum) * clamp(normalized, 0, 1))
  parameter.value = clamp(target, minimum, maximum)
end

local function apply_parameters(device, parameters, warnings)
  for _, setting in ipairs(parameters or {}) do
    local parameter = find_parameter(device, setting.names)
    if parameter then
      local ok, err = pcall(set_parameter, parameter, setting.normalized)
      if not ok then
        table.insert(warnings, ("Could not set %s on %s: %s"):format(table.concat(setting.names, "/"), device.name or "device", err))
      end
    else
      table.insert(warnings, ("Missing parameter %s on %s"):format(table.concat(setting.names, "/"), device.name or "device"))
    end
  end
end

local function rename_device(device, label)
  pcall(function()
    device.display_name = label
  end)
end

local function insert_device(track, device_spec, insert_index, warnings)
  local path = resolve_device_path(track, device_spec.candidates)
  if not path or path == "" then
    table.insert(warnings, ("Missing native device for %s (%s)"):format(device_spec.label, table.concat(device_spec.candidates, ", ")))
    return insert_index
  end

  local ok, device_or_err = pcall(function()
    return track:insert_device_at(path, insert_index)
  end)

  if not ok then
    table.insert(warnings, ("Could not insert %s: %s"):format(device_spec.label, device_or_err))
    return insert_index
  end

  local inserted_device = device_or_err or track.devices[insert_index]
  if not inserted_device then
    table.insert(warnings, ("Inserted %s but could not access it for setup"):format(device_spec.label))
    return insert_index + 1
  end

  rename_device(inserted_device, device_spec.label)
  apply_parameters(inserted_device, device_spec.parameters, warnings)
  return insert_index + 1
end

local function selected_insert_index(track)
  local selected_index = renoise.song().selected_device_index
  if selected_index and selected_index > 0 then
    return selected_index + 1
  end
  return #track.devices + 1
end

local function macro_reference_text()
  local lines = {
    TOOL_NAME,
    "",
    "Ableton rack macro reference:",
  }

  for _, macro in ipairs(MACROS) do
    table.insert(lines, ("- %s: current %d, default %d. %s"):format(macro.name, macro.current, macro.default, macro.note))
  end

  table.insert(lines, "")
  table.insert(lines, "Source rack topology:")
  table.insert(lines, "- Chain 1: Flanger, Glue Compressor, Frequency Shifter, AutoFilter, Multiband Dynamics, Limiter.")
  table.insert(lines, "- Chain 2: 8x Vinyl, AutoFilter, Erosion, Dark Hall Reverb, AutoFilter, Phaser, EQ8, Flanger, AutoFilter.")
  return table.concat(lines, "\n")
end

local function insert_tape_station()
  local song = renoise.song()
  local track = song.selected_track
  local warnings = {}
  local insert_index = selected_insert_index(track)

  for _, device_spec in ipairs(DEVICE_CHAIN) do
    insert_index = insert_device(track, device_spec, insert_index, warnings)
  end

  local message = ("%s inserted on track '%s'."):format(TOOL_NAME, track.name)
  if #warnings > 0 then
    message = message .. "\n\nSome approximations were skipped:\n- " .. table.concat(warnings, "\n- ")
  end
  renoise.app():show_message(message)
end

local function show_macro_reference()
  renoise.app():show_message(macro_reference_text())
end

renoise.tool():add_menu_entry {
  name = "Main Menu:Tools:SMACKOS Tape Station:Insert Tape Station Chain",
  invoke = insert_tape_station,
}

renoise.tool():add_menu_entry {
  name = "Main Menu:Tools:SMACKOS Tape Station:Show Ableton Macro Reference",
  invoke = show_macro_reference,
}

renoise.tool():add_keybinding {
  name = "Global:Tools:Insert SMACKOS Tape Station Chain",
  invoke = insert_tape_station,
}

