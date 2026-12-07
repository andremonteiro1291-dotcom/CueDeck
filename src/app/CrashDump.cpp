#include "app/CrashDump.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"

#include <juce_core/juce_core.h>

#include <csignal>
#include <cstdlib>

#if JUCE_WINDOWS
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <dbghelp.h>

#pragma comment(lib, "dbghelp.lib")

namespace cuedeck::app
{
namespace
{
bool writeMiniDump(EXCEPTION_POINTERS* pointers, const juce::File& outFile)
{
  const auto pathWide = outFile.getFullPathName().toWideCharPointer();
  HANDLE file = CreateFileW(pathWide, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE)
    return false;

  MINIDUMP_EXCEPTION_INFORMATION info {};
  info.ThreadId = GetCurrentThreadId();
  info.ExceptionPointers = pointers;
  info.ClientPointers = FALSE;

  const BOOL ok = MiniDumpWriteDump(GetCurrentProcess(),
                                    GetCurrentProcessId(),
                                    file,
                                    static_cast<MINIDUMP_TYPE>(MiniDumpWithDataSegs
                                                               | MiniDumpWithHandleData
                                                               | MiniDumpWithThreadInfo),
                                    pointers != nullptr ? &info : nullptr,
                                    nullptr,
                                    nullptr);
  CloseHandle(file);
  return ok == TRUE;
}

LONG WINAPI unhandledFilter(EXCEPTION_POINTERS* pointers)
{
  const auto stamp = juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S");
  const auto dump = AppPaths::crashesDirectory().getChildFile("CueDeck-" + stamp + ".dmp");
  const bool wrote = writeMiniDump(pointers, dump);

  const auto msg = wrote
                     ? (cuedeck::u8s(u8"O CueDeck encontrou um erro grave e vai fechar.\n\n")
                        + cuedeck::u8s(u8"Foi gravado um relatório em:\n")
                        + dump.getFullPathName()
                        + cuedeck::u8s(u8"\n\nEnvie este ficheiro (e o PDB da mesma build) à equipa."))
                     : cuedeck::u8s(u8"O CueDeck encontrou um erro grave e vai fechar.\n")
                       + cuedeck::u8s(u8"Não foi possível gravar o relatório de crash.");

  MessageBoxW(nullptr,
              msg.toWideCharPointer(),
              L"CueDeck",
              MB_OK | MB_ICONERROR | MB_SETFOREGROUND);

  return EXCEPTION_EXECUTE_HANDLER;
}

void abortHandler(int)
{
  unhandledFilter(nullptr);
  std::_Exit(3);
}
}

void installCrashDumpHandler()
{
  SetUnhandledExceptionFilter(unhandledFilter);
  std::signal(SIGABRT, abortHandler);
  _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
}
}
#else
namespace cuedeck::app
{
void installCrashDumpHandler() {}
}
#endif
