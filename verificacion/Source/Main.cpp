#include <JuceHeader.h>
#include "MainComponent.h"

class DJMusicApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "DJ Music"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override { return false; }
    void initialise(const juce::String&) override
    {
        window = std::make_unique<MainWindow>();
    }
    void shutdown() override { window.reset(); }
    void systemRequestedQuit() override { quit(); }
private:
    class MainWindow final : public juce::DocumentWindow
    {
    public:
        MainWindow()
            : juce::DocumentWindow("DJ Music", juce::Colour(0xff151922),
                                   juce::DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(true);
            setContentOwned(new MainComponent(), true);
            setResizable(true, false);
            setResizeLimits(1100, 700, 1800, 1200);
            centreWithSize(1180, 740);
            setVisible(true);
        }
        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }
    };
    std::unique_ptr<MainWindow> window;
};
START_JUCE_APPLICATION(DJMusicApplication)
