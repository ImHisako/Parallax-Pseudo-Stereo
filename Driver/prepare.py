"""Adatta il campione Microsoft fissato in build.ps1, esclusivamente nella copia di build."""
from pathlib import Path
import re
import sys

source = Path(sys.argv[1])
main, filters = source / "Main", source / "Filters"


def edit(file, updates, encoding="utf-8-sig"):
    text = file.read_text(encoding=encoding)
    for old, new in updates:
        if isinstance(old, tuple):
            start = text.index(old[0])
            end = text.index(old[1], start)
            text = text[:start] + new + text[end:]
        else:
            assert text.count(old) == 1, (file, old)
            text = text.replace(old, new)
    file.write_text(text, encoding=encoding)
    return text


edit(main / "adapter.cpp", [
    (("// Rendering streams are not saved", "UNICODE_STRING g_RegistryPath"), ""),
    (('__drv_requiresIRQL(PASSIVE_LEVEL)\nNTSTATUS\nGetRegistrySettings(', 'extern "C" DRIVER_INITIALIZE'), ""),
    (("    // Get registry configuration.", "    // Tell the class driver"), ""),
])
edit(main / "common.cpp", [
    ('#include "savedata.h"', ""),
    (("// CSaveData statics", "// Classes"), ""),
    ("    CSaveData::DestroyWorkItems();", ""),
    (("    // Initialize SaveData class.", "Done:"), "\n"),
])
edit(main / "minwavertstream.h", [
    ('#include "savedata.h"', ""),
    ('#include "ToneGenerator.h"', ""),
    (("    CSaveData ", "    GUID "), ""),
    (("    // Member variable as config params", "public:"), "\n"),
    ("    NTSTATUS ReadRegistrySettings();", ""),
])
# SimpleAudioSample ammette un solo adattatore e un solo stream per direzione.
# La memoria statica risiede nella sezione dati non paginabile del driver.
stream = edit(main / "minwavertstream.cpp", [
    ('#include "minwavertstream.h"', '''#include "minwavertstream.h"
#include "StereoPipe.h"
static parallax_mic::StereoPipe linkAudio;'''),
    (("NTSTATUS CMiniportWaveRTStream::ReadRegistrySettings()", "NTSTATUS\nCMiniportWaveRTStream::Init"), ""),
    (("    m_ulHostCaptureToneFrequency =", "    m_pPortStream = PortStream_;"), ""),
    (("    if (m_bCapture)\n    {\n        ReadRegistrySettings();", "    // Register this stream."),
     '''    if (pWfEx->nChannels != 2 || pWfEx->nSamplesPerSec != 48000 ||
        pWfEx->wBitsPerSample != 16 || pWfEx->nBlockAlign != 4 ||
        pWfEx->nAvgBytesPerSec != 192000)
        return STATUS_NO_MATCH;

'''),
    ("            m_pMiniport->StreamClosed(m_ulPin, this);",
     '''            linkAudio.running(m_bCapture != FALSE, false);
            if (!m_bCapture) linkAudio.protect(false);
            m_pMiniport->StreamClosed(m_ulPin, this);'''),
    (("    if (!m_bCapture && (!g_DoNotCreateDataFiles))", "    PHYSICAL_ADDRESS highAddress;"), ""),
    (("            // Wait until all work items are completed.", "            break;"), ""),
    (("    //if (!m_fCapture && !g_DoNotCreateDataFiles)", "    return STATUS_NOT_SUPPORTED;"), ""),
    ("    m_KsState = State_;",
     '''    if ((m_KsState == KSSTATE_RUN) != (State_ == KSSTATE_RUN))
        linkAudio.running(m_bCapture != FALSE, State_ == KSSTATE_RUN);
    m_KsState = State_;'''),
    ("        // Write sine wave to buffer.", "        // Receive stereo frames from Parallax."),
    ("        WriteBytes(ByteDisplacement);",
     '''        if (ByteDisplacement > m_ulDmaBufferSize)
        {
            linkAudio.discontinuity();
            RtlZeroMemory(m_pDmaBuffer, m_ulDmaBufferSize);
        }
        else WriteBytes(ByteDisplacement);'''),
    (("        if (!g_DoNotCreateDataFiles)\n", "    }\n    \n    // Increment the DMA position"),
     '''        if (ByteDisplacement > m_ulDmaBufferSize) linkAudio.discontinuity();
        else ReadBytes(ByteDisplacement);
'''),
    ("This function writes the audio buffer using a sine wave generator", "Receive PCM16 stereo frames or silence."),
    ("This function reads the audio buffer and saves the data in a file.", "Send PCM16 stereo frames to the capture pin."),
    ("m_ToneGenerator.GenerateSine(m_pDmaBuffer + bufferOffset, runWrite);",
     "linkAudio.receive(m_pDmaBuffer + bufferOffset, runWrite);"),
    ("m_SaveData.WriteData(m_pDmaBuffer + bufferOffset, runWrite);",
     "linkAudio.send(m_pDmaBuffer + bufferOffset, runWrite);"),
    (("    // Simple Audio Sample writes each stream seperately", "    // From MSDN:"),
     '''    // Refuse to route protected streams.
    if (!m_bCapture)
        linkAudio.protect(!NT_SUCCESS(ntStatus) || !drmRights || drmRights->CopyProtect ||
                          drmRights->DigitalOutputDisable || contentId != 0);

'''),
])
assert "m_SaveData" not in stream and "m_ToneGenerator" not in stream

wave = filters / "micarraywavtable.h"
text = wave.read_text(encoding="utf-8-sig")
text = text.replace("MICARRAY_32_BITS_PER_SAMPLE_PCM", "MICARRAY_16_BITS_PER_SAMPLE_PCM")
text = text.replace("32-bit", "16-bit").replace("32 Bits", "16 Bits")
text = re.sub(r"\b32\b", "16", text).replace("384000,", "192000,").replace("                8,", "                4,")
text = text.replace("        STATIC_AUDIO_SIGNALPROCESSINGMODE_RAW,", """        STATIC_AUDIO_SIGNALPROCESSINGMODE_DEFAULT,
        &MicArrayPinSupportedDeviceFormats[0].DataFormat
    },
    {
        STATIC_AUDIO_SIGNALPROCESSINGMODE_RAW,""")
assert "192000," in text and "STATIC_AUDIO_SIGNALPROCESSINGMODE_DEFAULT" in text
wave.write_text(text, encoding="utf-8")

# Lo schema di esempio dichiara controlli hardware simulati. Collegare i pin
# direttamente lascia volume e mute al motore di Windows in modalità condivisa.
for name, first, last in (
    ("MicArray1", "KSPIN_TOPO_MIC_ELEMENTS", "KSPIN_TOPO_BRIDGE"),
    ("Speaker", "KSPIN_TOPO_WAVEOUT_SOURCE", "KSPIN_TOPO_LINEOUT_DEST"),
):
    table = filters / (name.lower() + "toptable.h")
    connection = name + "TopoMiniportConnections"
    nodes = name + "TopologyNodes"
    topology = edit(table, [
        (("static\nPCPROPERTY_ITEM " + name + "PropertiesVolume[]",
          "static\nPCCONNECTION_DESCRIPTOR " + connection), ""),
        (("    //  FromNode,", "};"),
         "    { PCFILTER_NODE, " + first + ", PCFILTER_NODE, " + last + " }\n"),
        (("  SIZEOF_ARRAY(" + nodes + "),", "  SIZEOF_ARRAY(" + connection + "),"),
         "  0,                                            // NodeCount\n"
         "  NULL,                                         // Nodes\n"),
    ])
    assert "KSNODETYPE_MUTE" not in topology and "KSNODETYPE_VOLUME" not in topology

edit(filters / "micarray1toptable.h", [
    ("&KSNODETYPE_MICROPHONE_ARRAY,", "&KSNODETYPE_MICROPHONE,"),
    (("    },\n    {\n        &KSPROPSETID_Audio,\n        KSPROPERTY_AUDIO_MIC_ARRAY_GEOMETRY,", "};"),
     "    }\n"),
])
edit(filters / "micarraytopo.cpp", [
    (("pDesc->ChannelMapping = 0;", "\n"), "pDesc->ChannelMapping = KSAUDIO_SPEAKER_STEREO;"),
])

inf = (main / "SimpleAudioSample.inx").read_text(encoding="utf-16")
inf = inf[:inf.index("[SignatureAttributes]")] + inf[inf.index("[Manufacturer]"):]
inf = inf.replace("$ARCH$", "amd64").replace("...22000", "...19041").replace("$KMDFVERSION$", "1.31")
inf = inf.replace("02/22/2016, 1.0.0.1", "01/01/2026, 0.8.2.0")
inf = re.sub("simpleaudiosample", "ParallaxMic", inf, flags=re.IGNORECASE)
inf = inf.replace('TODO-Set-Provider', 'Parallax Audio').replace('TODO-Set-Manufacturer', 'Parallax Audio')
inf = inf.replace("TODO-Set-Copyright", "Microsoft Corporation and Parallax contributors")
inf = inf.replace("Virtual Audio Device (WDM) - Simple Audio Sample", "Parallax Stereo Mic")
inf = inf.replace("Internal Microphone Array - Front", "Parallax Stereo Mic")
inf = re.sub(r'="Simple Audio Sample [^"]*Speaker"', '="Parallax Send"', inf)
inf = re.sub(r'="Simple Audio Sample [^"]*Microphone Array - Front"', '="Parallax Stereo Mic"', inf)
inf = inf.replace("HKR,EP\\0,%PKEY_AudioEndpoint_Association%,,%KSNODETYPE_ANY%",
                  "HKR,EP\\0,%PKEY_AudioEndpoint_Association%,,%KSNODETYPE_ANY%\n"
                  "HKR,EP\\0,%NeverDefault%,0x00010001,0x00000307")
inf = inf.replace("[Strings]", '[Strings]\nNeverDefault="{F3E80BEF-1723-4FF2-BCC4-7F83DC5E46D4},3"')
assert "ROOT\\ParallaxMic" in inf and inf.count("%NeverDefault%") == 2 and "TODO-" not in inf
if sys.argv[2:] == ["--temporary"]:
    # ID PnP e servizio distinti. Windows associa l'INF al nodo software
    # richiesto dalla sessione, senza aggiornare un eventuale dispositivo ROOT.
    inf = inf.replace(r"ROOT\ParallaxMic", r"Parallax\StereoMicDev")
    inf = inf.replace("AddService=ParallaxMic,", "AddService=ParallaxMicDev,")
    inf = inf.replace("KmdfService = ParallaxMic,", "KmdfService = ParallaxMicDev,")
    if (r"ROOT\ParallaxMic" in inf or inf.count(r"Parallax\StereoMicDev") != 1
            or inf.count("ParallaxMicDev,") != 2 or "StartType=3" not in inf):
        raise ValueError("Configurazione temporanea del driver incoerente")
elif sys.argv[2:]:
    raise ValueError("Opzione di preparazione sconosciuta")
(source / "ParallaxMic.inf").write_text(inf, encoding="utf-16", newline="\r\n")
