-- ardour8-lua avvia il motore con il backend Dummy e un master stereo.
local session_dir = assert(os.getenv("RUNNER_TEMP")) .. "/ParallaxSession"
assert(create_session(session_dir, "ParallaxSession", 48000), "Creazione sessione fallita")
local master = Session:master_out()
assert(not master:isnil(), "Master assente")
local plugin = ARDOUR.LuaAPI.new_plugin(Session, "Parallax", ARDOUR.PluginType.VST3, "")
assert(not plugin:isnil(), "Parallax VST3 non caricato")
assert(master:add_processor_by_index(plugin, 0, nil, true) == 0, "Inserimento sul master fallito")
assert(master:nth_processor(0):name() == "Parallax", "VST3 assente sul master")
close_session()
print("PARALLAX_ARDOUR_OK")
