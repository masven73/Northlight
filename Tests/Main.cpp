// Northlight unit tests: a console app that runs every juce::UnitTest in this project.
// Exit code 0 = all passed, 1 = something failed (details are printed above the summary).
//
// Run:  bin\<Config>\Tests\Northlight_Tests.exe            all tests
//       bin\<Config>\Tests\Northlight_Tests.exe Presets    only the tests in one category
//       bin\<Config>\Tests\Northlight_Tests.exe --render <preset|init> <midi> <out.wav> [paramID=value ...]
//                                                          plays a MIDI file through a preset into a WAV file

#include <juce_gui_basics/juce_gui_basics.h>
#include "RenderTool.h"

namespace
{
    // Prints every test result line as it comes, and keeps failing tests from stopping in the debugger
    class ConsoleRunner : public juce::UnitTestRunner
    {
        void logMessage (const juce::String& message) override
        {
            std::cout << message << std::endl;
        }
    };
}

int main (int argc, char* argv[])
{
    // The processor and its parameters need JUCE's message manager
    juce::ScopedJuceInitialiser_GUI juce;

    if (argc > 1 && juce::String (argv[1]) == "--render")
    {
        juce::StringArray args;
        for (int i = 2; i < argc; ++i)
            args.add (juce::String::fromUTF8 (argv[i]));
        return RenderTool::run (args);
    }

    ConsoleRunner runner;
    runner.setAssertOnFailure (false);

    if (argc > 1)
        runner.runTestsInCategory (argv[1]);
    else
        runner.runAllTests();

    int tests = 0, failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        const auto* result = runner.getResult (i);
        tests    += result->passes + result->failures;
        failures += result->failures;
    }

    std::cout << "\n" << (failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED")
              << " (" << tests << " checks, " << failures << " failed)" << std::endl;

    return failures == 0 ? 0 : 1;
}
