#include "error_translator.hpp"

namespace ledart {

namespace {

bool contains(const std::string& text, const char* needle) {
    return text.find(needle) != std::string::npos;
}

std::string hint_for(const Diagnostic& diagnostic) {
    const std::string& message = diagnostic.message;

    if (contains(message, "No such file or directory")) {
        return "Check the #include name. Only ledart_app.hpp, headers under --source, and the C++ "
               "standard library are on the include path.";
    }
    if (contains(message, "was not declared in this scope") ||
        contains(message, "has not been declared") || contains(message, "does not name a type") ||
        contains(message, "is not a member of") || contains(message, "use of undeclared")) {
        return "Check the spelling, add the missing #include, or qualify the name with ledart::.";
    }
    if (contains(message, "ledart_app_frame") && contains(message, "does not define")) {
        return "Add the frame hook to the entry file; apps/examples/example1/main.cpp is a "
               "minimal application.";
    }
    if (contains(message, "undefined symbol")) {
        return "The application uses something that is not available at run time. Only the "
               "ledart API and the C++ standard library are linked.";
    }
    if (contains(message, "threw")) {
        return "Fix the exception in the application hook, such as an invalid argument or an "
               "out-of-range access.";
    }
    if (diagnostic.phase == "build") {
        if (contains(message, "expected")) {
            return "Check for a missing ';' or an unbalanced '{', '(' or '[' at or just before "
                   "the reported line.";
        }
        if (contains(message, "Cannot start the C++ compiler")) {
            return {}; // the message already says how to fix it
        }
        return "Fix the first error and run again; the application starts only after it "
               "compiles.";
    }
    return {};
}

} // namespace

TranslatedDiagnostic translate_diagnostic(const Diagnostic& diagnostic,
                                          const std::string& default_target) {
    TranslatedDiagnostic translated;
    translated.diagnostic = diagnostic;
    if (translated.diagnostic.phase.empty()) {
        translated.diagnostic.phase = "run";
    }
    if (translated.diagnostic.target.empty()) {
        translated.diagnostic.target = default_target;
    }
    if (diagnostic.severity == Severity::Error) {
        translated.hint = hint_for(translated.diagnostic);
    }
    return translated;
}

std::vector<TranslatedDiagnostic> translate_diagnostics(const std::vector<Diagnostic>& diagnostics,
                                                        const std::string& default_target) {
    std::vector<TranslatedDiagnostic> translated;
    translated.reserve(diagnostics.size());
    for (const Diagnostic& diagnostic : diagnostics) {
        translated.push_back(translate_diagnostic(diagnostic, default_target));
    }
    return translated;
}

} // namespace ledart
