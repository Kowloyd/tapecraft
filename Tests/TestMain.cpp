// TapecraftTests — console runner for all TAPECRAFT unit tests (JUCE UnitTest framework).
// Build only after authorisation (see Documentation/BUILD.md). Returns non-zero on failure.
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_gui_basics/juce_gui_basics.h>

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;     // message manager for Timers / ChangeBroadcasters
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);

    const juce::String category = argc > 1 ? juce::String (argv[1]) : juce::String ("TAPECRAFT");
    runner.runTestsInCategory (category, (juce::int64) 0x7A9EC2AF7);

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
        if (auto* r = runner.getResult (i)) failures += r->failures;

    std::printf ("\nTAPECRAFT tests finished: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
