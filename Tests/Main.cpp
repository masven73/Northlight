// Northlight unit tests: a console app that runs every juce::UnitTest in this project.
// Exit code 0 = all passed, 1 = something failed (details are printed above the summary).
//
// Run:  bin\<Config>\Tests\Northlight_Tests.exe            all tests
//       bin\<Config>\Tests\Northlight_Tests.exe Presets    only the tests in one category
//       bin\<Config>\Tests\Northlight_Tests.exe --render <preset|init> <midi> <out.wav> [paramID=value ...]
//                                                          plays a MIDI file through a preset into a WAV file
//       bin\<Config>\Tests\Northlight_Tests.exe --preset-to-cpp <preset> [category]
//                                                          prints a preset as C++ for FactoryPresets.cpp

#include <juce_gui_basics/juce_gui_basics.h>
#include "PresetTool.h"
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

// Windows gives plain main() its arguments without the letters its code page lacks (a preset's name can have any)
#if JUCE_WINDOWS
 static juce::String toString (const wchar_t* argument) { return { argument }; }
 int wmain (int argc, wchar_t* argv[])
#else
 static juce::String toString (const char* argument) { return juce::String::fromUTF8 (argument); }
 int main (int argc, char* argv[])
#endif
{
    // The processor and its parameters need JUCE's message manager
    juce::ScopedJuceInitialiser_GUI juce;

    juce::StringArray args;
    for (int i = 1; i < argc; ++i)
        args.add (toString (argv[i]));

    if (args[0] == "--render" || args[0] == "--preset-to-cpp")
    {
        const auto tool = args[0];
        args.remove (0);
        return tool == "--render" ? RenderTool::run (args) : PresetTool::run (args);
    }

    ConsoleRunner runner;
    runner.setAssertOnFailure (false);

    if (! args.isEmpty())
        runner.runTestsInCategory (args[0]);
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
