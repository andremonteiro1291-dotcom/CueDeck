#pragma once

namespace cuedeck::app
{
/** Regista o filtro de excepções não tratadas (mini-dump em AppPaths::crashesDirectory). */
void installCrashDumpHandler();
}
