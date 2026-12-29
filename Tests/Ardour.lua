-- ardour8-lua avvia il motore con il backend Dummy e un master stereo.
local session_dir = assert(os.getenv("RUNNER_TEMP")) .. "/ParallaxSession"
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
    local gain = nil
    for i = 0, instance:parameter_count() - 1 do
        if instance:parameter_label(i) == "Output Gain" then
            gain = i
        end
    end
    assert(gain, "Output Gain non esposto dal VST3")
    local _, curve, desc = ARDOUR.LuaAPI.plugin_automation(inserted, gain)
    local parameter = Evoral.Parameter(ARDOUR.AutomationType.PluginAutomation, 0, gain)
    local control = inserted:to_automatable():automation_control(parameter, false)
    assert(not control:isnil(), "Controllo di automazione assente")

    -- Due tratti costanti separati da una rampa. Leggi il valore del plugin
    -- durante la riproduzione, non soltanto quello scritto nella curva.
    local low = desc.lower + (desc.upper - desc.lower) * 0.25
    local high = desc.lower + (desc.upper - desc.lower) * 0.75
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
end
collectgarbage()
close_session()
print("PARALLAX_ARDOUR_OK")
