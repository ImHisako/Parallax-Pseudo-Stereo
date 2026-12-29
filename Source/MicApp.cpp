#include "MicStream.h"
#include "GUI/Theme.h"
#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>
#include <mmdeviceapi.h>
#include <propsys.h>
#include <wrl/client.h>
#include <initguid.h>
#include <functiondiscoverykeys_devpkey.h>

namespace
{
    namespace u = parallax::ui;
    using parallax::MicStream;

    // Il nome dell'endpoint è modificabile in Windows. Prima di aprire il
    // microfono controllare anche il nome dell'adattatore indicato dal driver.
    bool matchesAdapter(const juce::String& selected)
    {
        using Microsoft::WRL::ComPtr;
        ComPtr<IMMDeviceEnumerator> enumerator;
        ComPtr<IMMDeviceCollection> devices;
        UINT size = 0;
        if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                    IID_PPV_ARGS(enumerator.GetAddressOf())))
            || FAILED(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, devices.GetAddressOf()))
            || FAILED(devices->GetCount(&size))) return false;

        unsigned matches = 0;
        for (UINT i = 0; i < size; ++i)
        {
            ComPtr<IMMDevice> endpoint;
            ComPtr<IPropertyStore> props;
            if (FAILED(devices->Item(i, endpoint.GetAddressOf()))
                || FAILED(endpoint->OpenPropertyStore(STGM_READ, props.GetAddressOf()))) continue;
            auto read = [&](const PROPERTYKEY& key)
            {
                PROPVARIANT value {};
                juce::String result;
                if (SUCCEEDED(props->GetValue(key, &value)) && value.vt == VT_LPWSTR)
                    result = value.pwszVal;
                PropVariantClear(&value);
                return result;
            };
            if (read(PKEY_Device_FriendlyName) == selected)
            {
                const auto adapter = read(PKEY_DeviceInterface_FriendlyName);
                if (adapter != "Parallax Stereo Mic" && adapter != "Parallax Send") return false;
                ++matches;
            }
        }
        return matches == 1;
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
            refresh.onClick = [this] { scan(); };
            toggle.onClick = [this] { if (device) stop(); else start(); };
            uninstall.setTitle("Disinstalla il driver Parallax Stereo Mic");
            uninstall.onClick = [this]
            {
                if (device) return;
                const auto tool = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                                    .getSiblingFile("ParallaxRemoveMic.exe");
                if (! tool.existsAsFile() || ! tool.startAsProcess())
                    update("ParallaxRemoveMic.exe non disponibile. Estrai tutta la cartella Mic.");
                else
                    update("Dopo la disinstallazione premi Aggiorna.");
            };
            status.setColour(juce::Label::textColourId, u::soft);
            addAndMakeVisible(input);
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
            u::label(g, "MIC IN", 20, 17, 72, u::mint);
        }

        void resized() override
        {
            const int w = getWidth();
            input.setBounds(94, 11, w - 386, 34);
            refresh.setBounds(w - 281, 11, 100, 34);
            toggle.setBounds(w - 170, 11, 152, 34);
            status.setBounds(15, 48, w - 200, 32);
            uninstall.setBounds(w - 170, 50, 152, 28);
            editor->setBounds(0, 84, w, getHeight() - 84);
        }

        bool idle() const { return ! device && ! stream.active() && ! toggle.isEnabled(); }

    private:
        void scan()
        {
            const auto prior = input.getText();
            input.clear(juce::dontSendNotification);
            output.clear();
            type.reset(juce::AudioIODeviceType::createAudioIODeviceType_WASAPI(juce::WASAPIDeviceMode::shared));
            if (type)
            {
                type->scanForDevices();
                output = MicStream::destination(type->getDeviceNames(false));
                int index = 0, razer = 0, previous = 0;
                for (const auto& name : type->getDeviceNames(true))
                {
                    if (MicStream::isParallax(name)) continue;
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
            input.setEnabled(! running);
            refresh.setEnabled(! running);
            uninstall.setEnabled(! running);
            toggle.setEnabled(running || (input.getSelectedId() > 0 && output.isNotEmpty()));
            toggle.setButtonText(running ? "Ferma microfono" : "Avvia microfono");
            toggle.setColour(juce::TextButton::buttonColourId, running ? u::copper : u::mint);
            toggle.setColour(juce::TextButton::textColourOffId, u::ink);
            if (message.isEmpty())
            {
                if (running) message = "Invio attivo a " + output + "    /    48 kHz stereo    /    In Discord scegli Parallax Stereo Mic";
                else if (output.isEmpty()) message = "Nessuna uscita Parallax univoca. Serve il driver firmato Parallax Stereo Mic. Poi premi Aggiorna.";
                else if (! input.getSelectedId()) message = "Seleziona un ingresso fisico a 48 kHz.";
                else message = "Microfono spento    /    Destinazione stereo    " + output;
            }
            status.setText(message, juce::dontSendNotification);
        }

        void start()
        {
            if (! type || device || ! input.getSelectedId() || output.isEmpty()) return;
            const auto source = input.getText();
            type->scanForDevices();
            if (MicStream::destination(type->getDeviceNames(false)) != output
                || ! type->getDeviceNames(true).contains(source) || MicStream::isParallax(source))
                return stop("Dispositivi cambiati. Premi Aggiorna.");
            if (! matchesAdapter(output))
                return stop("Adattatore Parallax non verificato. Invio bloccato.");
            device.reset(type->createDevice(output, source));
            if (! device) return stop("Apertura WASAPI fallita. Controlla il driver e il microfono.");
            const auto error = device->open(juce::BigInteger(1), juce::BigInteger(3),
                                            MicStream::sampleRate, device->getDefaultBufferSize());
            if (error.isNotEmpty()) return stop("Verifica i 48 kHz e i permessi del microfono. " + error);
            if (! stream.prepare(device->getCurrentBufferSizeSamples())) return stop("Formato non compatibile.");
            device->start(&stream);
            if (! stream.active()) return stop("Richiesti un ingresso mono e una destinazione stereo a 48 kHz.");
            update();
            startTimerHz(4);
        }

        void stop(const juce::String& reason = {})
        {
            stopTimer();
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
                stop("Flusso interrotto. Verifica i dispositivi e premi Aggiorna.");
        }

        MicStream stream;
        std::unique_ptr<juce::AudioProcessorEditor> editor { stream.processor.createEditor() };
        juce::ComboBox input;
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
                setApplicationReturnValue(panel.idle() ? 0 : 1);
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
