// @public
#pragma once
#include "TextAnalysis/TextAnalysisConfig.h"

#include <optional>

#include "Syntax/Syntax.h"
#include "TextAnalysis/Lexer.h"

namespace Citron {

TEXTANALYSIS_API SScript* ParseScript(Lexer* lexer, SFactory& factory);

}