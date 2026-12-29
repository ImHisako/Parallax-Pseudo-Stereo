-- ardour8-lua avvia il motore con il backend Dummy e un master stereo.
local session_dir = assert(os.getenv("RUNNER_TEMP")) .. "/ParallaxSession"
local function port(instance, name)
    for i = 0, instance:parameter_count() - 1 do
        if instance:parameter_label(i) == name then
            return i
        end
    end
    error(name .. " non esposto dal VST3")
end

local low, high, width_value, node_value, expected_motion
local function report(instance, stage)
    print("PARALLAX_VALUES", stage, "Width", instance:get_parameter(port(instance, "Width")), width_value,
          "Motion", instance:get_parameter(port(instance, "Motion")), expected_motion, "Curve 1",
          instance:get_parameter(port(instance, "Curve 1")), node_value)
    if io and io.stdout then io.stdout:flush() end
end
assert(create_session(session_dir, "ParallaxSession", 48000), "Creazione sessione fallita")
do
    local master = Session:master_out()
    assert(not master:isnil(), "Master assente")
    local plugin = ARDOUR.LuaAPI.new_plugin(Session, "Parallax", ARDOUR.PluginType.VST3, "")
    assert(not plugin:isnil(), "Parallax VST3 non caricato")
    assert(master:add_processor_by_index(plugin, 0, nil, true) == 0, "Inserimento sul master fallito")
    -- Il master contiene anche processori interni che non sono plugin.
    local inserted = master:nth_plugin(0)
    assert(not inserted:isnil() and inserted:name() == "Parallax", "VST3 assente sul master")

    -- Cerca la porta pubblicata da VST3, senza assumere l'ordine del wrapper.
    local instance = inserted:to_plugininsert():plugin(0)
    local width = port(instance, "Width")
    -- Lascia passare i primi blocchi del motore Dummy prima del gesto utente.
    sleep(0.1)
    local pad = instance:preset_by_label("Synth Pad")
    assert(pad and pad.valid and instance:load_preset(pad), "Preset di fabbrica Synth Pad non richiamato")
    sleep(0.2)
    local _, _, motion_range = ARDOUR.LuaAPI.plugin_automation(inserted, port(instance, "Motion"))
    expected_motion = motion_range.lower + (motion_range.upper - motion_range.lower) * 0.48
    print("Synth Pad Motion", instance:get_parameter(port(instance, "Motion")), "atteso", expected_motion)
    assert(math.abs(instance:get_parameter(port(instance, "Motion")) - expected_motion) < 0.001,
           "Il preset Synth Pad non ha aggiornato Motion")
    print("PARALLAX_PRESET_OK")
    local node = port(instance, "Curve 1")
    local _, _, bounds = ARDOUR.LuaAPI.plugin_automation(inserted, node)
    node_value = bounds.lower + (bounds.upper - bounds.lower) * 0.25
    assert(ARDOUR.LuaAPI.set_processor_param(inserted, node, node_value), "Punto Draw rifiutato")
    local _, _, range = ARDOUR.LuaAPI.plugin_automation(inserted, width)
    width_value = range.lower + (range.upper - range.lower) * 0.75
    assert(ARDOUR.LuaAPI.set_processor_param(inserted, width, width_value), "Width rifiutato")
    local gain = port(instance, "Output Gain")
    local _, curve, desc = ARDOUR.LuaAPI.plugin_automation(inserted, gain)
    local parameter = Evoral.Parameter(ARDOUR.AutomationType.PluginAutomation, 0, gain)
    local control = inserted:to_automatable():automation_control(parameter, false)
    assert(not control:isnil(), "Controllo di automazione assente")

    -- Due tratti costanti separati da una rampa. Leggi il valore del plugin
    -- durante la riproduzione, non soltanto quello scritto nella curva.
    low = desc.lower + (desc.upper - desc.lower) * 0.25
    high = desc.lower + (desc.upper - desc.lower) * 0.75
    curve:clear_list()
    curve:add(Temporal.timepos_t(0), low, false, false)
    curve:add(Temporal.timepos_t(24000), low, false, false)
    curve:add(Temporal.timepos_t(48000), high, false, false)
    curve:add(Temporal.timepos_t(144000), high, false, false)
    control:set_automation_state(ARDOUR.AutoState.Play)
    local origin = ARDOUR.TransportRequestSource.TRS_UI
    Session:request_roll(origin)
    local first, last
    for i = 1, 500 do
        sleep(0.01)
        local position = Session:transport_sample()
        if position > 2400 and position < 22000 then
            first = instance:get_parameter(gain)
        elseif position > 52800 then
            last = instance:get_parameter(gain)
            break
        end
    end
    Session:request_stop(false, false, origin)
    local tolerance = 0.01 * (desc.upper - desc.lower)
    print("Output Gain", first, last, "attesi", low, high, "posizione", Session:transport_sample())
    assert(first and last and math.abs(first - low) < tolerance and math.abs(last - high) < tolerance,
           "Il parametro VST3 non segue l'automazione in riproduzione")
    print("PARALLAX_AUTOMATION_OK")
    for i = 1, 200 do
        if not Session:transport_rolling() then break end
        sleep(0.01)
    end
    assert(not Session:transport_rolling(), "Trasporto ancora in movimento")
    report(instance, "prima del salvataggio")
    assert(Session:save_state("", false, false, false, false, false) == 0, "Sessione non salvata")
end
collectgarbage()
close_session()

assert(load_session(session_dir, "ParallaxSession"), "Riapertura della sessione fallita")
do
    local inserted = Session:master_out():nth_plugin(0)
    assert(not inserted:isnil() and inserted:name() == "Parallax", "VST3 non ripristinato")
    local instance = inserted:to_plugininsert():plugin(0)
    report(instance, "riapertura")
    sleep(0.2)
    report(instance, "dopo ripresa audio")
    local width = instance:get_parameter(port(instance, "Width"))
    local motion = port(instance, "Motion")
    assert(math.abs(instance:get_parameter(motion) - expected_motion) < 0.001,
           "Il richiamo di Synth Pad non e' sopravvissuto alla riapertura")
    assert(math.abs(width - width_value) < 0.001, "Width non ripristinato")
    assert(math.abs(instance:get_parameter(port(instance, "Curve 1")) - node_value) < 0.001,
           "Traiettoria Draw non ripristinata")
    local _, curve = ARDOUR.LuaAPI.plugin_automation(inserted, port(instance, "Output Gain"))
    assert(math.abs(curve:eval(Temporal.timepos_t(12000)) - low) < 0.001 and
           math.abs(curve:eval(Temporal.timepos_t(72000)) - high) < 0.001, "Curva non ripristinata")
    print("PARALLAX_SESSION_OK")
end
collectgarbage()
close_session()
print("PARALLAX_ARDOUR_OK")
