#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "dsl/dsl.hpp"

namespace {

#ifndef DSL_EXAMPLES_DIR
#define DSL_EXAMPLES_DIR "examples"
#endif

std::filesystem::path examplesDir() {
  return std::filesystem::path{DSL_EXAMPLES_DIR};
}

std::string readFile(const std::filesystem::path &Path) {
  std::ifstream In(Path, std::ios::binary);
  EXPECT_TRUE(In.is_open()) << "Не удалось открыть файл: " << Path.string();
  return std::string(std::istreambuf_iterator<char>(In),
                     std::istreambuf_iterator<char>());
}

std::vector<std::filesystem::path> exampleFiles() {
  std::vector<std::filesystem::path> Files;
  for (const auto &Entry :
       std::filesystem::directory_iterator(examplesDir())) {
    if (Entry.is_regular_file() && Entry.path().extension() == ".dsl") {
      Files.push_back(Entry.path());
    }
  }
  std::sort(Files.begin(), Files.end());
  return Files;
}

bool hasErrors(const std::vector<dsl::Diagnostic> &Diagnostics) {
  for (const auto &Diag : Diagnostics) {
    if (Diag.Severity == dsl::DiagnosticSeverity::Error) {
      return true;
    }
  }
  return false;
}

} // namespace

TEST(Examples, DirectoryExistsAndHasExamples) {
  EXPECT_TRUE(std::filesystem::is_directory(examplesDir()))
      << "Каталог примеров не найден: " << examplesDir();
  EXPECT_FALSE(exampleFiles().empty()) << "В каталоге examples нет .dsl файлов";
}

TEST(Examples, PlatformStandardParsesChecksAndRoundTrips) {
  const std::filesystem::path Path = examplesDir() / "platform_standard.dsl";
  ASSERT_TRUE(std::filesystem::exists(Path))
      << "Не найден эталонный пример: " << Path;

  const std::string Source = readFile(Path);
  ASSERT_FALSE(Source.empty());

  const dsl::ParseResult Parsed = dsl::parse(Source);
  EXPECT_FALSE(Parsed.HasSyntaxErrors);
  EXPECT_FALSE(hasErrors(Parsed.Diagnostics));

  const dsl::CheckResult Checked = dsl::check(Source);
  EXPECT_FALSE(hasErrors(Checked.Diagnostics))
      << "Эталон платформы должен проверяться без ошибок";
  EXPECT_EQ(Checked.Lookahead, dsl::LookaheadLevel::Ok);

  const std::string Printed = dsl::print(Parsed.Ast);
  const dsl::ParseResult Reparsed = dsl::parse(Printed);
  ASSERT_FALSE(Reparsed.HasSyntaxErrors);
  EXPECT_TRUE(dsl::astEqual(Parsed.Ast, Reparsed.Ast));
}

TEST(Examples, AllExamplesParseCheckAndRoundTrip) {
  const auto Files = exampleFiles();
  ASSERT_FALSE(Files.empty());

  for (const auto &Path : Files) {
    SCOPED_TRACE(Path.filename().string());
    const std::string Source = readFile(Path);
    ASSERT_FALSE(Source.empty());

    const dsl::ParseResult Parsed = dsl::parse(Source);
    EXPECT_FALSE(Parsed.HasSyntaxErrors);
    EXPECT_FALSE(hasErrors(Parsed.Diagnostics));

    const dsl::CheckResult Checked = dsl::check(Source);
    EXPECT_FALSE(hasErrors(Checked.Diagnostics));

    const std::string Printed = dsl::print(Parsed.Ast);
    const dsl::ParseResult Reparsed = dsl::parse(Printed);
    ASSERT_FALSE(Reparsed.HasSyntaxErrors);
    EXPECT_TRUE(dsl::astEqual(Parsed.Ast, Reparsed.Ast));
  }
}
