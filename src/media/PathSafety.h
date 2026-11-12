#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck::media
{
/** Regras anti path-traversal para media relativa e nomes de ficheiro. */
bool isSafeRelativeMediaPath(const juce::String& relativePath) noexcept;
bool isSafeFileName(const juce::String& fileName) noexcept;
juce::String sanitizeFileName(const juce::String& fileName);
}
