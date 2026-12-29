#include "MicStream.h"
#include "MicRouting.h"
#include "GUI/Theme.h"
#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>
#include <initguid.h>
#include <mmreg.h>
#include <mmdeviceapi.h>
#include <propsys.h>
#include <wrl/client.h>
#include <functiondiscoverykeys_devpkey.h>

namespace
{
    namespace u = parallax::ui;
    using parallax::MicStream;
    using parallax::MicDriver;
    using parallax::MicRouting;

    // Il nome dell'endpoint è modificabile in Windows. Prima di aprire il
    // microfono controllare anche il nome dell'adattatore indicato dal driver.
    MicRouting endpoints()
    {
        using Microsoft::WRL::ComPtr;
        ComPtr<IMMDeviceEnumerator> enumerator;
        ComPtr<IMMDeviceCollection> devices;
        UINT size = 0;
        if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                    IID_PPV_ARGS(enumerator.GetAddressOf())))
            || FAILED(enumerator->EnumAudioEndpoints(eAll, DEVICE_STATE_ACTIVE, devices.GetAddressOf()))
            || FAILED(devices->GetCount(&size))) return {};

        MicRouting result;
        for (UINT i = 0; i < size; ++i)
        {
            ComPtr<IMMDevice> endpoint;
            ComPtr<IMMEndpoint> direction;
            EDataFlow flow = eAll;
            ComPtr<IPropertyStore> props;
            if (FAILED(devices->Item(i, endpoint.GetAddressOf()))
                || FAILED(endpoint.As(&direction)) || FAILED(direction->GetDataFlow(&flow))
                || FAILED(endpoint->OpenPropertyStore(STGM_READ, props.GetAddressOf()))) continue;
            auto read = [&](const PROPERTYKEY& key)
            {
                PROPVARIANT value {};
                std::wstring text;
                if (SUCCEEDED(props->GetValue(key, &value)) && value.vt == VT_LPWSTR && value.pwszVal)
                    text = value.pwszVal;
                PropVariantClear(&value);
                return text;
            };
            MicRouting::Port port { read(PKEY_Device_FriendlyName), read(PKEY_DeviceInterface_FriendlyName) };
            PROPVARIANT format {};
            if (SUCCEEDED(props->GetValue(PKEY_AudioEngine_DeviceFormat, &format))
                && format.vt == VT_BLOB && format.blob.cbSize >= sizeof(WAVEFORMATEX))
                port.channels = reinterpret_cast<const WAVEFORMATEX*>(format.blob.pBlobData)->nChannels;
            PropVariantClear(&format);
            (flow == eRender ? result.playback : result.capture).push_back(std::move(port));
        }
        return result;
    }

    class MicPanel final : public juce::Component, private juce::Timer
    {
    public:
        explicit MicPanel(bool probe = false)
        {
            setOpaque(true);
            input.setTitle("Microfono fisico");
            input.setTextWhenNothingSelected("Scegli il microfono");
            input.setColour(juce::ComboBox::backgroundColourId, u::field);
            input.setColour(juce::ComboBox::textColourId, u::text);
            input.onChange = [this] { update(); };
            mode.setTitle("Elaborazione del microfono");
            mode.addItem("Effetti in Parallax Mic", 1);
            mode.addItem("Bridge per Equalizer APO", 2);
            mode.setSelectedId(1, juce::dontSendNotification);
            mode.setColour(juce::ComboBox::backgroundColourId, u::field);
            mode.onChange = [this] { update(); };
            driver.setTitle("Driver di destinazione");
            driver.addItem("Driver Parallax", int(MicDriver::parallax));
            driver.addItem("VB-CABLE", int(MicDriver::vbCable));
            driver.setColour(juce::ComboBox::backgroundColourId, u::field);
            driver.setColour(juce::ComboBox::textColourId, u::mint);
            driver.onChange = [this] { update(); };
            refresh.onClick = [this] { scan(); };
            toggle.onClick = [this] { if (device) stop(); else start(); };
            uninstall.setTitle("Disinstalla il driver Parallax Stereo Mic");
            uninstall.onClick = [this]
            {
                if (device || cable()) return;
                const auto tool = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                                    .getSiblingFile("ParallaxRemoveMic.exe");
                if (! tool.existsAsFile() || ! tool.startAsProcess())
                    update("ParallaxRemoveMic.exe non disponibile. Estrai tutta la cartella Mic.");
                else
                    update("Dopo la disinstallazione premi Aggiorna.");
            };
            status.setColour(juce::Label::textColourId, u::soft);
            addAndMakeVisible(input);
            addAndMakeVisible(mode);
            addAndMakeVisible(driver);
            addAndMakeVisible(refresh);
            addAndMakeVisible(toggle);
            addAndMakeVisible(uninstall);
            addAndMakeVisible(status);
            editor->setResizable(false, false);
            addAndMakeVisible(*editor);
            setSize(u::width, u::height + 84);
            if (! probe) scan();
            else update();
        }

        ~MicPanel() override { stop(); }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(u::ink);
            g.setColour(u::card);
            g.fillRect(0, 0, getWidth(), 84);
            if (bridge()) paintBridge(g);
        }

        void resized() override
        {
            const int w = getWidth();
            input.setBounds(18, 11, w - 518, 34);
            mode.setBounds(w - 490, 11, 199, 34);
            refresh.setBounds(w - 281, 11, 100, 34);
            toggle.setBounds(w - 170, 11, 152, 34);
            driver.setBounds(18, 50, 156, 28);
            status.setBounds(180, 48, w - (cable() ? 195 : 358), 32);
            uninstall.setBounds(w - 170, 50, 152, 28);
            editor->setBounds(0, 84, w, getHeight() - 84);
        }

        bool checkModes()
        {
            const auto idle = [this] { return ! device && ! stream.active() && ! toggle.isEnabled() && mode.isEnabled(); };
            if (! idle() || bridge() || ! editor->isVisible()) return false;
            const auto patch = stream.processor.bank.capture();
            mode.setSelectedId(2, juce::sendNotificationSync);
            if (! idle() || ! bridge() || editor->isVisible()) return false;
            setSize(700, 568);
            if (! createComponentSnapshot(getLocalBounds()).isValid()) return false;
            mode.setSelectedId(1, juce::sendNotificationSync);
            if (! idle() || bridge() || ! editor->isVisible() || ! uninstall.isEnabled()) return false;

            // Simula un PC con il solo VB-CABLE senza aprire dispositivi reali.
            ports.playback = { { L"CABLE Input", L"VB-Audio Virtual Cable", 2 } };
            ports.capture = { { L"CABLE Output", L"VB-Audio Virtual Cable", 2 },
                              { L"Microfono", L"USB Audio", 1 } };
            input.addItem("Microfono", 1);
            input.setSelectedId(1, juce::dontSendNotification);
            driver.setSelectedId(0, juce::dontSendNotification);
            update();
            if (! cable() || ! toggle.isEnabled() || output != "CABLE Input"
                || ! status.getText().contains("CABLE Output") || uninstall.isVisible()) return false;
            mode.setSelectedId(2, juce::sendNotificationSync);
            if (! bridge() || ! cable() || editor->isVisible() || ! toggle.isEnabled()
                || ! createComponentSnapshot(getLocalBounds()).isValid()) return false;
            ports.playback = { { L"Parallax Send", L"Parallax Stereo Mic", 2 } };
            update();
            if (! cable() || ! idle() || output.isNotEmpty()) return false;
            driver.setSelectedId(int(MicDriver::parallax), juce::sendNotificationSync);
            return ! cable() && bridge() && toggle.isEnabled() && uninstall.isVisible()
                && output == "Parallax Send" && ! stream.active() && patch == stream.processor.bank.capture();
        }

    private:
        bool bridge() const { return mode.getSelectedId() == 2; }
        bool cable() const { return driver.getSelectedId() == int(MicDriver::vbCable); }
        MicDriver selectedDriver() const { return cable() ? MicDriver::vbCable : MicDriver::parallax; }
        juce::String discordInput() const { return cable() ? "CABLE Output" : "Parallax Stereo Mic"; }

        void paintBridge(juce::Graphics& g) const
        {
            const int w = std::min(760, getWidth() - 48);
            const int h = 394;
            g.addTransform(juce::AffineTransform::translation(float((getWidth() - w) / 2),
                                                             float(84 + (getHeight() - 84 - h) / 2)));
            u::label(g, "PARALLAX MIC    /    BRIDGE", 0, 0, w - 230, u::mint, 15);
            u::label(g, device ? "INVIO ATTIVO" : "MICROFONO SPENTO", w - 220, 0, 220,
                     device ? u::copper : u::soft, 14, juce::Justification::centredRight);

            u::panel(g, 0, 40, w, 148);
            u::label(g, "Segnale prima di Equalizer APO", 22, 56, w - 210, u::text, 18);
            const auto level = juce::Decibels::gainToDecibels(peak, -60.0f);
            const auto readout = level > -60 ? juce::String(level, 1) + " dBFS" : juce::String(" < -60 dBFS");
            u::label(g, readout, w - 180, 56, 156, peak >= 1 ? u::copper : u::mint, 16,
                     juce::Justification::centredRight);
            for (int channel = 0; channel < 2; ++channel)
            {
                const int y = 93 + 24 * channel;
                u::label(g, channel == 0 ? "L" : "R", 24, y - 6, 20, u::soft);
                g.setColour(u::field);
                g.fillRect(50, y, w - 74, 10);
                g.setColour(peak >= 1 ? u::copper : u::mint);
                g.fillRect(50, y, juce::roundToInt((w - 74) * (level + 60) / 60), 10);
            }
            u::label(g, "48 kHz    /    Mono su L e R    /    0 dB    /    Effetti locali esclusi",
                     22, 147, w - 44, u::soft, 15);

            u::panel(g, 0, 204, w, 148);
            u::label(g, "Controlla gli effetti dal plugin VST2", 22, 220, w - 44, u::text, 18);
            u::label(g, cable() ? "1    In Equalizer APO scegli solo l'uscita CABLE Input."
                                : "1    In Equalizer APO scegli solo l'uscita Parallax Send.", 22, 256, w - 44, u::soft, 16);
            u::label(g, "2    Carica Parallax.dll una sola volta e regola gli effetti nel plugin.", 22, 284, w - 44, u::soft, 16);
            u::label(g, "3    In Discord scegli " + discordInput() + " come ingresso.", 22, 312, w - 44, u::soft, 16);
            u::label(g, "Senza elaborazione esterna la voce resta al centro. Ferma il microfono per cambiare modo.",
                     0, 372, w, u::soft, 14);
        }

        void scan()
        {
            const auto prior = input.getText();
            input.clear(juce::dontSendNotification);
            ports = {};
            type.reset(juce::AudioIODeviceType::createAudioIODeviceType_WASAPI(juce::WASAPIDeviceMode::shared));
            if (type)
            {
                type->scanForDevices();
                ports = endpoints();
                int index = 0, razer = 0, previous = 0;
                for (const auto& name : type->getDeviceNames(true))
                {
                    if (! ports.allowedInput(name.toWideCharPointer())) continue;
                    input.addItem(name, ++index);
                    if (name == prior) previous = index;
                    if (name.containsIgnoreCase("Seiren V2 Pro")) razer = index;
                }
                input.setSelectedId(previous ? previous : razer, juce::dontSendNotification);
            }
            update();
        }

        void update(juce::String message = {})
        {
            const bool running = device != nullptr;
            // Scegli automaticamente solo all'apertura. Dopo Aggiorna non
            // passare mai a un altro driver se quello scelto scompare.
            if (driver.getSelectedId() == 0)
            {
                const bool onlyCable = ports.destination(MicDriver::parallax).empty()
                                    && ! ports.destination(MicDriver::vbCable).empty();
                driver.setSelectedId(int(onlyCable ? MicDriver::vbCable : MicDriver::parallax),
                                     juce::dontSendNotification);
            }
            output = juce::String(ports.destination(selectedDriver()).c_str());
            input.setEnabled(! running);
            mode.setEnabled(! running);
            driver.setEnabled(! running);
            uninstall.setVisible(! cable());
            resized();
            mode.setColour(juce::ComboBox::textColourId, bridge() ? u::mint : u::text);
            editor->setVisible(! bridge());
            repaint();
            refresh.setEnabled(! running);
            uninstall.setEnabled(! running && ! cable());
            toggle.setEnabled(running || (input.getSelectedId() > 0 && output.isNotEmpty()));
            toggle.setButtonText(running ? "Ferma microfono" : "Avvia microfono");
            toggle.setColour(juce::TextButton::buttonColourId, running ? u::copper : u::mint);
            toggle.setColour(juce::TextButton::textColourOffId, u::ink);
            if (message.isEmpty())
            {
                if (output.isEmpty()) message = cable()
                    ? "Verifica CABLE Input e CABLE Output stereo di VB-CABLE, poi premi Aggiorna."
                    : "Controlla il driver Parallax o scegli VB-CABLE, poi premi Aggiorna.";
                else if (! input.getSelectedId()) message = "Seleziona un ingresso fisico a 48 kHz.";
                else message = juce::String(running ? "Invio attivo" : "Microfono spento")
                             + "    /    " + output + "    /    In Discord scegli " + discordInput();
            }
            status.setText(message, juce::dontSendNotification);
        }

        void start()
        {
            if (! type || device || ! input.getSelectedId() || output.isEmpty()) return;
            const auto source = input.getText();
            type->scanForDevices();
            const auto current = endpoints();
            if (current.destination(selectedDriver()) != output.toWideCharPointer()
                || ! current.allowedInput(source.toWideCharPointer())
                || ! type->getDeviceNames(false).contains(output) || ! type->getDeviceNames(true).contains(source))
                return stop("Dispositivi cambiati. Premi Aggiorna.");
            device.reset(type->createDevice(output, source));
            if (! device) return stop("Apertura WASAPI fallita. Controlla il driver e il microfono.");
            const auto error = device->open(juce::BigInteger(1), juce::BigInteger(3),
                                            MicStream::sampleRate, device->getDefaultBufferSize());
            if (error.isNotEmpty()) return stop("Verifica i 48 kHz e i permessi del microfono. " + error);
            const auto selected = bridge() ? MicStream::Mode::bridge : MicStream::Mode::local;
            if (! stream.prepare(device->getCurrentBufferSizeSamples(), selected)) return stop("Formato non compatibile.");
            device->start(&stream);
            if (! stream.active()) return stop("Richiesti un ingresso mono e una destinazione stereo a 48 kHz.");
            update();
            startTimerHz(bridge() ? 24 : 4);
        }

        void stop(const juce::String& reason = {})
        {
            stopTimer();
            peak = 0;
            if (device)
            {
                device->stop();
                device->close();
                device.reset();
                stream.processor.releaseResources();
            }
            update(reason);
        }

        void timerCallback() override
        {
            if (! stream.active() || ! device || ! device->isPlaying())
                return stop("Flusso interrotto. Verifica i dispositivi e premi Aggiorna.");
            if (bridge())
            {
                peak = std::max(stream.takeBridgePeak(), peak * 0.88f);
                repaint(0, 84, getWidth(), getHeight() - 84);
            }
        }

        MicStream stream;
        std::unique_ptr<juce::AudioProcessorEditor> editor { stream.processor.createEditor() };
        MicRouting ports;
        juce::ComboBox input, mode, driver;
        float peak = 0;
        juce::Label status;
        juce::TextButton refresh { "Aggiorna" }, toggle, uninstall { "Disinstalla driver" };
        juce::String output;
        std::unique_ptr<juce::AudioIODeviceType> type;
        std::unique_ptr<juce::AudioIODevice> device;
    };

    class MicWindow final : public juce::DocumentWindow
    {
    public:
        MicWindow() : DocumentWindow("Parallax Mic", u::ink, minimiseButton | closeButton)
        {
            setUsingNativeTitleBar(true);
            setContentOwned(new MicPanel(), true);
            setResizable(true, true);
            setResizeLimits(700, 568, 2080, 1524);
            centreWithSize(getWidth(), getHeight());
            setVisible(true);
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    class MicApp final : public juce::JUCEApplication
    {
    public:
        const juce::String getApplicationName() override { return "Parallax Mic"; }
        const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
        bool moreThanOneInstanceAllowed() override { return false; }
        void initialise(const juce::String& args) override
        {
            if (args.trim() == "--self-test")
            {
                MicPanel panel(true);
                setApplicationReturnValue(panel.checkModes() ? 0 : 1);
                quit();
                return;
            }
            window = std::make_unique<MicWindow>();
        }
        void shutdown() override { window.reset(); }
        void systemRequestedQuit() override { quit(); }

    private:
        std::unique_ptr<MicWindow> window;
    };
}

// Il target usa il codice condiviso del plugin senza il wrapper Standalone.
JUCE_CREATE_APPLICATION_DEFINE(MicApp)
JUCE_MAIN_FUNCTION_DEFINITION
