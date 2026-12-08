#pragma once
#include "ReExp.h"
#include "MIR/MCreate.h"
#include "MIR/MRead.h"

#include "SmExpected.h"

namespace Citron {
class IDesignatedDiagnostic;
class SExp;
class SExp_String;
class SExp_IntLiteral;
class SExp_BoolLiteral;
class SExp_NullLiteral;
class SExp_BinaryOp;
class SExp_UnaryOp;
class SExp_Lambda;
class SExp_Indexer;
class SExp_List;
class SExp_New;
class SExp_Shared;
class SExp_Is;
class SExp_As;
class SExp_Inline;
class RType;
struct MExp_IntLiteral;
struct MExp_BoolLiteral;
struct MExp_Is;
struct MLoc_ListIndexer;
struct MInitExp_String;
struct MInitExp_NewClass;
struct MInitExp_Shared;
struct MInitExp_As;
struct MSharedExp;
struct SmTranslationContexts;

SmExpected<MInitExp_String*> TranslateSExp_StringToMInitExp_String(SExp_String* sExp, SmTranslationContexts& contexts);
SmExpected<MExp_IntLiteral*> TranslateSExp_IntLiteralToMExp_IntLiteral(SExp_IntLiteral* sExp, SmTranslationContexts& contexts);
SmExpected<MExp_BoolLiteral*> TranslateSExp_BoolLiteralToMExp_BoolLiteral(SExp_BoolLiteral* sExp, SmTranslationContexts& contexts);
// MExp, InitExp양쪽 다 리턴 가능한 경우, ReExp를 리턴하도록 한다
SmExpected<ReExp> TranslateSExp_NullLiteralToReExp(SExp_NullLiteral* sExp, RType* hintType, SmTranslationContexts& contexts);
SmExpected<ReExp> TranslateSExp_BinaryOpToReExp(SExp_BinaryOp* sExp, SmTranslationContexts& contexts);
SmExpected<ReExp> TranslateSExp_UnaryOpToReExp(SExp_UnaryOp* sExp, RType* hintType, SmTranslationContexts& contexts);
SmExpected<ReExp> TranslateSExp_LambdaToReExp(SExp_Lambda* sExp, SmTranslationContexts& contexts);
SmExpected<MLoc_ListIndexer*> TranslateSExp_IndexerToMLoc_ListIndexer(SExp_Indexer* sExp, SmTranslationContexts& contexts);
SmExpected<MInitExp*> TranslateSExp_ListToMInitExp(SExp_List* exp, RType* hintType, SmTranslationContexts& contexts);

SmExpected<MInitExp_NewClass*> TranslateSExp_NewToMInitExp_NewClass(SExp_New* exp, SmTranslationContexts& contexts);
SmExpected<MInitExp_Shared*> TranslateSExp_SharedToMInitExp_Shared(SExp_Shared* sExp, RType* hintType, SmTranslationContexts& contexts);

SmExpected<MExp_Is*> TranslateSExp_IsToMExp_Is(SExp_Is* sExp, SmTranslationContexts& contexts);
SmExpected<MInitExp_As*> TranslateSExp_AsToMInitExp_As(SExp_As* sExp, SmTranslationContexts& contexts);
SmExpected<ReExp> TranslateSExp_InlineToReExp(SExp_Inline* sExp, RType* hintType, SmTranslationContexts& contexts);

SmExpected<MCreate> TranslateSExpToMCreate(SExp* sExp, RType* hintType, SmTranslationContexts& contexts);
SmExpected<MRead> TranslateSExpToMRead(SExp* sExp, RType* hintType, SmTranslationContexts& contexts);
SmExpected<MLoc*> TranslateSExpToMLoc(SExp* sExp, RType* hintType, bool bMaterializeExp, IDesignatedDiagnostic* notLocationDiag, SmTranslationContexts& contexts);

SmExpected<MSharedExp*> TranslateSExpToMSharedExp(SExp* sExp, SmTranslationContexts& contexts);


} // namespace Citron