-- Misura di sessione distinta dal benchmark isolato di processBlock.
-- Il motore Dummy non collega dispositivi audio e non registra l'ingresso.
local dir = assert(os.getenv("RUNNER_TEMP")) .. "/ParallaxProfile"
assert(create_session(dir, "ParallaxProfile", 48000), "Creazione sessione di carico fallita")
do
    local master, engine = Session:master_out(), Session:engine()
    assert(not master:isnil() and engine:running(), "Motore o master non disponibile")
    for n = 1, 20 do
        local plugin = ARDOUR.LuaAPI.new_plugin(Session, "Parallax", ARDOUR.PluginType.VST3, "Synth Pad")
        assert(not plugin:isnil(), "Caricamento VST3 fallito")
        assert(master:add_processor_by_index(plugin, 0, nil, true) == 0, "Inserimento VST3 fallito")
    end
    for i = 0, 19 do
        local processor = master:nth_plugin(i)
        assert(not processor:isnil() and processor:name() == "Parallax", "Manca un'istanza del plugin")
    end
    local origin = ARDOUR.TransportRequestSource.TRS_UI
    Session:request_roll(origin)
    sleep(10)
    local first = Session:transport_sample()
    local total, peak, seen = 0, 0, 0
    for i = 1, 240 do
        sleep(0.25)
        local load = engine:get_dsp_load()
        assert(load == load and load >= 0 and load < math.huge, "Carico DSP non valido")
        total = total + load
        peak = math.max(peak, load)
        seen = seen + 1
    end
    local elapsed = Session:transport_sample() - first
    assert(elapsed > 0 and engine:running(), "Il trasporto si è fermato")
    Session:request_stop(false, false, origin)
    print(string.format("PARALLAX_LOAD_OK instances=20 rate=48000 frames=%d samples=%d observations=%d mean=%.3f peak=%.3f",
          Session:get_block_size(), elapsed, seen, total / seen, peak))
end
collectgarbage()
close_session()
