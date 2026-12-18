#include "dsl/check.hpp"
#include "dsl/version.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

namespace {

constexpr int kExitOk = 0;
constexpr int kExitDiagnostics = 1;
constexpr int kExitUsageOrIo = 2;
constexpr std::size_t kReadChunkBytes = 4096;
constexpr std::size_t kInputLimitBytes = dsl::kMaxSourceBytes + 1;

struct Options {
  bool PrintMode = false;
  bool ShowHelp = false;
  bool ShowVersion = false;
  std::optional<std::string> InputPath;
};

void printUsage(std::ostream &Out) {
  Out << "Использование: dsl_check [КЛЮЧ]... [ФАЙЛ|-]\n"
         "\n"
         "Проверяет или канонически форматирует стратегию на DSL.\n"
         "Без ФАЙЛА или с «-» читает текст из стандартного ввода.\n"
         "\n"
         "Ключи:\n"
         "  -p, --print    вывести отформатированный текст вместо проверки\n"
         "  -h, --help     показать эту справку и выйти\n"
         "  -V, --version  показать версию и выйти\n"
         "\n"
         "Диагностики печатаются в stderr в формате line:col КОД сообщение.\n"
         "Коды возврата: 0 — ошибок нет (предупреждения допустимы),\n"
         "1 — найдены ошибки, 2 — ошибка аргументов или ввода-вывода.\n"
         "\n"
         "Примеры:\n"
         "  dsl_check strategy.dsl\n"
         "  cat strategy.dsl | dsl_check\n"
         "  dsl_check --print strategy.dsl > formatted.dsl\n";
}

bool parseArguments(int Argc, char **Argv, Options &ParsedOptions,
                    std::string &Error) {
  bool OptionsEnded = false;
  for (int Index = 1; Index < Argc; ++Index) {
    const std::string_view Arg = Argv[Index];
    if (!OptionsEnded && Arg == "--") {
      OptionsEnded = true;
      continue;
    }
    if (!OptionsEnded && Arg.size() > 1 && Arg.front() == '-') {
      if (Arg == "-p" || Arg == "--print") {
        ParsedOptions.PrintMode = true;
        continue;
      }
      if (Arg == "-h" || Arg == "--help") {
        ParsedOptions.ShowHelp = true;
        return true;
      }
      if (Arg == "-V" || Arg == "--version") {
        ParsedOptions.ShowVersion = true;
        return true;
      }
      Error = "неизвестный ключ «" + std::string(Arg) + "»";
      return false;
    }
    if (ParsedOptions.InputPath.has_value()) {
      Error = "указано больше одного файла со стратегией";
      return false;
    }
    ParsedOptions.InputPath = std::string(Arg);
  }
  return true;
}

bool readStream(std::istream &Input, std::string &Source) {
  Source.clear();
  std::array<char, kReadChunkBytes> Buffer{};
  while (Source.size() < kInputLimitBytes) {
    const std::size_t Remaining = kInputLimitBytes - Source.size();
    const std::size_t Chunk = std::min(Remaining, Buffer.size());
    Input.read(Buffer.data(), static_cast<std::streamsize>(Chunk));
    const std::streamsize Count = Input.gcount();
    Source.append(Buffer.data(), static_cast<std::size_t>(Count));
    if (static_cast<std::size_t>(Count) < Chunk) {
      return !Input.bad() && Input.eof();
    }
  }
  return !Input.bad();
}

bool readInput(const Options &ParsedOptions, std::string &Source,
               std::string &Error) {
  if (!ParsedOptions.InputPath.has_value() || *ParsedOptions.InputPath == "-") {
    if (!readStream(std::cin, Source)) {
      Error = "не удалось прочитать стандартный ввод";
      return false;
    }
    return true;
  }
  std::ifstream Input(*ParsedOptions.InputPath, std::ios::binary);
  if (!Input.is_open()) {
    Error = "не удалось открыть файл «" + *ParsedOptions.InputPath + "»";
    return false;
  }
  if (!readStream(Input, Source)) {
    Error = "не удалось прочитать файл «" + *ParsedOptions.InputPath + "»";
    return false;
  }
  return true;
}

void printDiagnostic(const dsl::Diagnostic &Diag) {
  std::cerr << Diag.Range.Start.Line << ':' << Diag.Range.Start.Column << ' '
            << Diag.Code << ' ' << Diag.Message << '\n';
}

bool printDiagnostics(const std::vector<dsl::Diagnostic> &Diagnostics) {
  bool HasError = false;
  for (const dsl::Diagnostic &Diag : Diagnostics) {
    printDiagnostic(Diag);
    if (Diag.Severity == dsl::DiagnosticSeverity::Error) {
      HasError = true;
    }
  }
  return HasError;
}

int runCheckMode(std::string_view Source) {
  const dsl::CheckResult Checked = dsl::check(Source);
  const bool HasError = printDiagnostics(Checked.Diagnostics);
  return HasError ? kExitDiagnostics : kExitOk;
}

int runPrintMode(std::string_view Source) {
  dsl::ParseResult Parsed = dsl::parse(Source);
  dsl::sortDiagnostics(Parsed.Diagnostics);
  const bool HasError = printDiagnostics(Parsed.Diagnostics);
  if (Parsed.HasSyntaxErrors || HasError) {
    return kExitDiagnostics;
  }
  const std::string Formatted = dsl::print(Parsed.Ast);
  std::cout << Formatted;
  if (!std::cout) {
    std::cerr
        << "dsl_check: не удалось записать результат в стандартный вывод\n";
    return kExitUsageOrIo;
  }
  return kExitOk;
}

} // namespace

int main(int Argc, char **Argv) {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  Options ParsedOptions;
  std::string Error;
  if (!parseArguments(Argc, Argv, ParsedOptions, Error)) {
    std::cerr << "dsl_check: " << Error << '\n';
    printUsage(std::cerr);
    return kExitUsageOrIo;
  }
  if (ParsedOptions.ShowHelp) {
    printUsage(std::cout);
    return kExitOk;
  }
  if (ParsedOptions.ShowVersion) {
    std::cout << "dsl_check " << dsl::version() << '\n';
    return kExitOk;
  }

  std::string Source;
  if (!readInput(ParsedOptions, Source, Error)) {
    std::cerr << "dsl_check: " << Error << '\n';
    return kExitUsageOrIo;
  }
  if (ParsedOptions.PrintMode) {
    return runPrintMode(Source);
  }
  return runCheckMode(Source);
}
