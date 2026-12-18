#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <vector>

#include "dsl/dsl.hpp"

namespace {

dsl::Diagnostic makeDiag(std::string Code, std::size_t StartLine,
                         std::size_t StartCol, std::size_t EndLine,
                         std::size_t EndCol) {
  dsl::Diagnostic Diag;
  Diag.Code = std::move(Code);
  Diag.Severity = dsl::DiagnosticSeverity::Error;
  Diag.Range.Start = {StartLine, StartCol};
  Diag.Range.End = {EndLine, EndCol};
  Diag.Message = "x";
  return Diag;
}

bool hasErrorCode(const std::vector<dsl::Diagnostic> &Diagnostics,
                  const std::string &Code) {
  for (const auto &Diag : Diagnostics) {
    if (Diag.Code == Code && Diag.Severity == dsl::DiagnosticSeverity::Error) {
      return true;
    }
  }
  return false;
}

} // namespace

TEST(ApiTest, SortDiagnosticsOrdersByRangeAndCode) {
  std::vector<dsl::Diagnostic> Diagnostics;
  Diagnostics.push_back(makeDiag("E-TYPE", 2, 1, 2, 5));
  Diagnostics.push_back(makeDiag("E-SYN", 1, 5, 1, 6));
  Diagnostics.push_back(makeDiag("E-LA01", 2, 1, 2, 5));
  Diagnostics.push_back(makeDiag("E-SYN", 1, 1, 1, 2));

  dsl::sortDiagnostics(Diagnostics);

  ASSERT_EQ(Diagnostics.size(), 4U);
  EXPECT_EQ(Diagnostics[0].Range.Start.Line, 1U);
  EXPECT_EQ(Diagnostics[0].Range.Start.Column, 1U);
  EXPECT_EQ(Diagnostics[0].Code, "E-SYN");

  EXPECT_EQ(Diagnostics[1].Range.Start.Line, 1U);
  EXPECT_EQ(Diagnostics[1].Range.Start.Column, 5U);
  EXPECT_EQ(Diagnostics[1].Code, "E-SYN");

  EXPECT_EQ(Diagnostics[2].Range.Start.Line, 2U);
  EXPECT_EQ(Diagnostics[2].Code, "E-LA01");
  EXPECT_EQ(Diagnostics[3].Range.Start.Line, 2U);
  EXPECT_EQ(Diagnostics[3].Code, "E-TYPE");
}

TEST(ApiTest, SortDiagnosticsIsStableForEqualKeys) {
  std::vector<dsl::Diagnostic> Diagnostics;
  dsl::Diagnostic First = makeDiag("W-LA01", 3, 4, 3, 8);
  First.Message = "first";
  dsl::Diagnostic Second = makeDiag("W-LA01", 3, 4, 3, 8);
  Second.Message = "second";
  Diagnostics.push_back(First);
  Diagnostics.push_back(Second);

  dsl::sortDiagnostics(Diagnostics);

  ASSERT_EQ(Diagnostics.size(), 2U);
  EXPECT_EQ(Diagnostics[0].Message, "first");
  EXPECT_EQ(Diagnostics[1].Message, "second");
}

TEST(ApiTest, ApplyEditsEmptyListReturnsSource) {
  const std::string Source =
      "rule \"r\" when true then cancel because \"ok\"\n";
  EXPECT_EQ(dsl::applyEdits(Source, {}), Source);
}

TEST(ApiTest, ApplyEditsAppliesNonOverlappingEditsOutOfOrder) {
  const std::string Source =
      "param a = 1\nrule \"r\" when close > 5 then cancel because \"x\"\n";
  std::vector<dsl::TextEdit> Edits;

  dsl::TextEdit ReplaceNumber;
  ReplaceNumber.Range.Start = {2, 23};
  ReplaceNumber.Range.End = {2, 24};
  ReplaceNumber.Replacement = "a";
  Edits.push_back(ReplaceNumber);

  dsl::TextEdit InsertParam;
  InsertParam.Range.Start = {1, 1};
  InsertParam.Range.End = {1, 1};
  InsertParam.Replacement = "# header\n";
  Edits.push_back(InsertParam);

  const std::string Result = dsl::applyEdits(Source, Edits);
  EXPECT_EQ(Result, "# header\nparam a = 1\n"
                    "rule \"r\" when close > a then cancel because \"x\"\n");
}

TEST(ApiTest, ApplyEditsSupportsInsertReplaceAndDelete) {
  const std::string Source = "abcdef\n";

  std::vector<dsl::TextEdit> Edits;
  dsl::TextEdit DeleteCd;
  DeleteCd.Range.Start = {1, 3};
  DeleteCd.Range.End = {1, 5};
  DeleteCd.Replacement = "";
  Edits.push_back(DeleteCd);

  dsl::TextEdit InsertX;
  InsertX.Range.Start = {1, 1};
  InsertX.Range.End = {1, 1};
  InsertX.Replacement = "X";
  Edits.push_back(InsertX);

  dsl::TextEdit ReplaceF;
  ReplaceF.Range.Start = {1, 6};
  ReplaceF.Range.End = {1, 7};
  ReplaceF.Replacement = "Z";
  Edits.push_back(ReplaceF);

  EXPECT_EQ(dsl::applyEdits(Source, Edits), "XabeZ\n");
}

TEST(ApiTest, PrintFormatsParensAndEscapesBecause) {
  const std::string Source =
      "param a = -2 range -10..10 step 0.5\n"
      "rule \"q\\\"w\\\\e\" when not (not (a < 0)) and -(-close[1]) > 0\n"
      "  then buy 10 lots market gtc\n"
      "  because \"{{x}} {sma(close, 5)[1] + 1} \\\"ok\\\" \\\\\"\n"
      "rule \"c\" when false then cancel because \"done\"\n";

  const dsl::ParseResult Parsed = dsl::parse(Source);
  ASSERT_FALSE(Parsed.HasSyntaxErrors);

  const std::string Printed = dsl::print(Parsed.Ast);
  const std::string Expected =
      "param a = -2 range -10..10 step 0.5\n"
      "\n"
      "rule \"q\\\"w\\\\e\"\n"
      "  when not (not a < 0) and -(-close[1]) > 0\n"
      "  then buy 10 lots\n"
      "  because \"{{x}} {sma(close, 5)[1] + 1} \\\"ok\\\" \\\\\"\n"
      "\n"
      "rule \"c\"\n"
      "  when false\n"
      "  then cancel\n"
      "  because \"done\"\n";
  EXPECT_EQ(Printed, Expected);

  const dsl::ParseResult Reparsed = dsl::parse(Printed);
  ASSERT_FALSE(Reparsed.HasSyntaxErrors);
  EXPECT_TRUE(dsl::astEqual(Parsed.Ast, Reparsed.Ast));
}

TEST(ApiTest, PrintFormatsNestedExpressionsDeterministically) {
  const std::string Source =
      "rule \"r\" when not (a or b) and (c < d) and -(e + f) * g == 0\n"
      "  then buy 1 lots\n"
      "  because \"ok\"\n";

  const dsl::ParseResult Parsed = dsl::parse(Source);
  ASSERT_FALSE(Parsed.HasSyntaxErrors);

  const std::string Printed = dsl::print(Parsed.Ast);
  const std::string Expected =
      "rule \"r\"\n"
      "  when not (a or b) and c < d and -(e + f) * g == 0\n"
      "  then buy 1 lots\n"
      "  because \"ok\"\n";
  EXPECT_EQ(Printed, Expected);
}

TEST(ApiTest, ParseRejectsInvalidUtf8) {
  const std::string Bad =
      std::string("rule \"r\" when true then cancel because \"ok") +
      static_cast<char>(0xFF) + "\"\n";
  const dsl::ParseResult Parsed = dsl::parse(Bad);
  EXPECT_TRUE(Parsed.HasSyntaxErrors);
  EXPECT_TRUE(hasErrorCode(Parsed.Diagnostics, "E-SYN"));

  const dsl::CheckResult Checked = dsl::check(Bad);
  ASSERT_FALSE(Checked.Diagnostics.empty());
  EXPECT_TRUE(hasErrorCode(Checked.Diagnostics, "E-SYN"));
}

TEST(ApiTest, ParseRejectsSourceLargerThanLimit) {
  const std::string Big(dsl::kMaxSourceBytes + 1, 'a');
  const dsl::ParseResult Parsed = dsl::parse(Big);
  EXPECT_TRUE(Parsed.HasSyntaxErrors);
  ASSERT_FALSE(Parsed.Diagnostics.empty());
  EXPECT_EQ(Parsed.Diagnostics[0].Code, "E-SYN");

  const dsl::CheckResult Checked = dsl::check(Big);
  ASSERT_FALSE(Checked.Diagnostics.empty());
  EXPECT_EQ(Checked.Diagnostics[0].Code, "E-SYN");
}
