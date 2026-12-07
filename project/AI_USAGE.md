# AI Usage

## 1. AI Tool Used

ChatGPT by OpenAI was used as an AI-assisted programming and learning tool during the development of the ECE 361 Project 20 Fermentation Controller.

## 2. Purpose of AI Assistance

ChatGPT provided assistance with the following aspects of the project:

- Interpreting the project requirements.
- Organizing the project directory and module interfaces.
- Generating initial C source files and header files.
- Implementing opaque abstract data types.
- Developing the table-driven finite state machine.
- Implementing temperature control and hysteresis.
- Implementing the binary search tree and dynamic-array stack.
- Integrating the HW1 bit-field functions.
- Integrating the provided iom361 hardware simulation library.
- Developing the scenario parser and simulated clock.
- Implementing chronological time-window reports.
- Generating unit tests and scenario test cases.
- Calculating expected scenario outputs.
- Developing the Makefile and aggregate test runner.
- Troubleshooting compilation and execution problems.
- Drafting and revising project documentation.

AI assistance included some code generation including explaining why some code was not working and helped debugging.

In addition to this AI also gave a draft of what code could be used.

Which I would then use and modify to complete and meet the project requirments.

Another a big contribution AI had was explaning how the code would work after it was written.

The code was sent to AI so that it could then explain in detail how the code actually worked.

That way I was sure the code did what I was expecting it to do.

One of the last things AI was used was to help generate the testing codes to ensure that most tests were thorough.

Finally have AI help generate the test code also made me feel a bit more confident that I was testing as much as possible.

## 3. Student Testing and Verification

I executed the compilation commands, unit tests, scenario comparisons, and sanitizer tests in my Ubuntu WSL terminal inside of VScode.

I integrated the generated files into my project, made corrections, and provided terminal output for debugging and verification.

The controller was compiled using GCC with C11, Wall, and Wextra enabled.

The final standard and sanitized test runs both produced:

```text
Tests: 553 passed, 0 failed
```

The tests included 539 unit checks and 14 scenario output comparisons.

AddressSanitizer, UndefinedBehaviorSanitizer, and memory leak detection were enabled during sanitizer testing. No sanitizer errors were reported.

## 4. Example of an AI Error

The initial AI-generated sensor test suite did not completely satisfy the assignment's temperature conversion testing requirements.

The assignment required testing temperature conversion at 0 degrees Celsius, 100 degrees Celsius, and at least one controller threshold.

The initial test suite included a temperature of 0 degrees Celsius, several controller thresholds, and a humidity reading of 100 percent. However, it omitted a temperature reading of 100 degrees Celsius.

This omission was identified during a later review of the assignment requirements which I caught after reading the requirements again.

The correction was to add the following test:

```c
test_reading(base, 100.0f, 50.0f,
             100.0f, 50.0f, timestamp);
```

The additional test increased the sensor test count from 51 to 55 checks. All 55 checks passed in both standard and sanitized executions.

This example demonstrates that AI-generated tests can execute successfully while still omitting an explicit assignment requirement.

Comparing the implementation against the original specification is necessary even when all existing tests pass.

## 5. Additional Development Difficulties

During scenario development, shell heredoc commands were accidentally included in scenario files rather than executed in the terminal. This caused the scenario parser to reject the start timestamp and prevented the expected output comparison from succeeding.

The unwanted command lines were removed, the files were normalized, and the scenario tests were executed again successfully.

Windows Smart App Control also prevented execution of a newly compiled test executable. Development and testing were moved to Ubuntu WSL without disabling the Windows security feature.

## 6. Limitations of AI Assistance

AI-generated code, explanations, documentation, and expected outputs may contain mistakes or incomplete interpretations of the assignment.

Successful test execution provides evidence for the tested behavior but does not guarantee that every possible defect has been eliminated.
