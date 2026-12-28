#include <string>
#include <vector>

#include "check.h"
#include "line_reader.h"

struct Seen {
  std::vector<std::string> lines;
  int tooLong = 0;
};

static Seen feedAll(LineReader &reader, const std::string &text) {
  Seen seen;
  for (char c : text) {
    std::string line;
    switch (reader.feed(c, line)) {
      case LineReader::Line: seen.lines.push_back(line); break;
      case LineReader::TooLong: ++seen.tooLong; break;
      case LineReader::None: break;
    }
  }
  return seen;
}

static void testLineEndings() {
  LineReader reader;
  Seen seen = feedAll(reader, "help\nstatus\r\n");
  CHECK(seen.lines == (std::vector<std::string>{"help", "status"}));
}

static void testArrivesInPieces() {
  LineReader reader;
  CHECK(feedAll(reader, "he").lines.empty());
  CHECK(feedAll(reader, "lp\n").lines == std::vector<std::string>{"help"});
}

static void testBlankLinesIgnored() {
  LineReader reader;
  Seen seen = feedAll(reader, "\r\n\n  \n");
  CHECK(seen.lines.empty() && seen.tooLong == 0);
}

static void testLongestLine() {
  LineReader reader;
  std::string longest(96, 'a');
  CHECK(feedAll(reader, longest + "\r\n").lines == std::vector<std::string>{longest});
}

static void testTooLongIsRefusedOnce() {
  LineReader reader;
  Seen seen = feedAll(reader, std::string(97, 'a') + "bbb\nhelp\n");
  CHECK(seen.tooLong == 1);
  CHECK(seen.lines == std::vector<std::string>{"help"});  // the next line still works
}

static void testSplitCommand() {
  Command c = splitCommand("  set  name   my room ");
  CHECK(c.verb == "set" && c.key == "name" && c.value == "my room");
  c = splitCommand("get");
  CHECK(c.verb == "get" && c.key.empty() && c.value.empty());
}

int main() {
  testLineEndings();
  testArrivesInPieces();
  testBlankLinesIgnored();
  testLongestLine();
  testTooLongIsRefusedOnce();
  testSplitCommand();
  return checkResult();
}
