#include <cstdlib>
#include <cstdio>
#include <fmt/format.h>
#if defined(_WIN32)
     #include <io.h>
#else
     #include <unistd.h>
#endif

#include "utils/consolewriter.h"

namespace
{
     const char *StatusColor(const std::string &Status)
     {
          if (Status == "OK")
          {
               return "\033[32m";
          }
          if (Status == "ERROR" || Status == "CRIT")
          {
               return "\033[31m";
          }
          if (Status == "WARN")
          {
               return "\033[33m";
          }
          return "\033[36m";
     }

     bool UseColor()
     {
          const char *NoColor = std::getenv("NO_COLOR");
          const char *Term = std::getenv("TERM");
#if defined(_WIN32)
          return _isatty(_fileno(stdout)) != 0 && NoColor == nullptr &&
#else
          return isatty(STDOUT_FILENO) != 0 && NoColor == nullptr &&
#endif
                 (Term == nullptr || std::string(Term) != "dumb");
     }

     bool UseErrorColor()
     {
          const char *NoColor = std::getenv("NO_COLOR");
          const char *Term = std::getenv("TERM");
#if defined(_WIN32)
          return _isatty(_fileno(stderr)) != 0 && NoColor == nullptr &&
#else
          return isatty(STDERR_FILENO) != 0 && NoColor == nullptr &&
#endif
                 (Term == nullptr || std::string(Term) != "dumb");
     }
}

void ConsoleWriter::WriteStatus(const std::string &Status, const std::string &Message, bool Newline, bool Flush)
{
     const std::string Label = "[ " + Status + " ]";
     if (UseColor())
     {
          fmt::print("{}{}\033[0m ", StatusColor(Status), Label);
     }
     else
     {
          fmt::print("{} ", Label);
     }

     fmt::print("{}", Message);
     if (Newline)
     {
          fmt::print("\n");
     }
     if (Flush)
     {
          fflush(stdout);
     }
}

void ConsoleWriter::WriteError(const std::string &Message, bool Flush)
{
     if (UseErrorColor())
     {
          fmt::print(stderr, "\033[31m[ ERROR ]\033[0m {}", Message);
     }
     else
     {
          fmt::print(stderr, "[ ERROR ] {}", Message);
     }

     fmt::print(stderr, "\n");
     if (Flush)
     {
          fflush(stderr);
     }
}

void ConsoleWriter::WriteStartup(const std::string &Message, bool Newline, bool Flush)
{
     WriteStatus("INFO", Message, Newline, Flush);
}

void ConsoleWriter::WriteStartupPlain(const std::string &Message, bool Flush)
{
     fmt::print("{}\n", Message);
     if (Flush)
     {
          fflush(stdout);
     }
}

