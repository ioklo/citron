#include "SyntaxCodeGenerator.h"

#include <iostream>
#include <filesystem>

#include "Misc.h"

using namespace std;
using namespace std::filesystem;

namespace Citron {

void GenerateSyntax(path rootPath)
{   
    // [src]/Syntax/Public/Syntax/Syntaxes.g.h
    // [src]/Syntax/Syntaxes.g.ixx
    // [src]/Syntax/Syntaxes.g.cpp
    path hPath = [rootPath]() mutable { return rootPath.append("src").append("Syntax").append("Public").append("Syntax").append("Syntaxes.g.h"); }();
    // path ixxPath = [rootPath]() mutable { return rootPath.append("src").append("Syntax").append("Syntaxes.g.ixx"); }();
    path cppPath = [rootPath]() mutable { return rootPath.append("src").append("Syntax").append("Syntaxes.g.cpp"); }();

    ostringstream hStream, cppStream;

    //  
    hStream << R"---(// @public
#pragma once
#include "Syntax/SyntaxConfig.h"

#include <string>
#include <vector>
#include <optional>
#include <memory>
#include <variant>

#include "Infra/Json.h"
#include "Infra/Unreachable.h"

namespace Citron {
class SFactory;
)---";

    cppStream << R"---(#include "Syntaxes.g.h"

#include "Infra/Json.h"

using namespace std;

namespace Citron {

namespace {
struct ToJsonVisitor {
    template<typename T>
    JsonItem operator()(T* t) { return t->ToJson(); }

    template<typename T>
    JsonItem operator()(T& t) { return t.ToJson(); }
};
}

)---";

    CommonInfo commonInfo = { .linkage = "SYNTAX_API" };

    vector<ItemInfo> itemInfos {

        // Stmt
        ForwardClassDeclsInfo {
            .names {
                "SStmt",
                "SStmt_Command",
                "SStmt_VarDecl",
                "SStmt_If",
                "SStmt_For",
                "SStmt_While",
                "SStmt_Switch",
                "SStmt_Continue",
                "SStmt_Break",
                "SStmt_Leave",
                "SStmt_Return",
                "SStmt_Block",
                "SStmt_Blank",
                "SStmt_Exp",
                "SStmt_Task",
                "SStmt_Await",
                "SStmt_Async",
                "SStmt_Foreach",
                "SStmt_Yield",
                "SStmt_Directive",
            }
        },

        // SExp
        ForwardClassDeclsInfo {
            .names {
                "SExp",
                "SExp_Identifier",
                "SExp_String",
                "SExp_IntLiteral",
                "SExp_BoolLiteral",
                "SExp_NullLiteral",
                "SExp_BinaryOp",
                "SExp_UnaryOp",
                "SExp_Call",
                "SExp_Lambda",
                "SExp_Indexer",
                "SExp_Member",
                "SExp_List",
                "SExp_New",
                "SExp_Shared",
                "SExp_Is",
                "SExp_As",
                "SExp_Inline",
            }
        },

        // VarDeclType
        ForwardClassDeclsInfo {
            .names { 
                "SVarDeclType",
                "SVarDeclType_Var",
                "SVarDeclType_VarRef",
                "SVarDeclType_Ref",
                "SVarDeclType_Normal" 
            },
        },

        // TypeExp
        ForwardClassDeclsInfo {
            .names {
                "STypeExp",
                "STypeExp_Id",
                "STypeExp_Member",
                "STypeExp_Nullable",
                "STypeExp_Shared",
                "STypeExp_Box",
                "STypeExp_Ptr",
                "STypeExp_Local",
            }
        },

        ForwardClassDeclsInfo {
            .names {
                "SStringExpElement",
                "SStringExpElement_Text",
                "SStringExpElement_Exp"
            }
        },

        ForwardClassDeclsInfo {
            .names {
                "SLambdaExpBody",
                "SLambdaExpBody_Stmts",
                "SLambdaExpBody_Exp"
            }
        },

        ForwardClassDeclsInfo {
            .names {
                "SEmbeddableStmt",
                "SEmbeddableStmt_Single",
                "SEmbeddableStmt_Block"
            }
        },

        ForwardClassDeclsInfo {
            .names {
                "SForStmtInitializer",
                "SForStmtInitializer_Exp",
                "SForStmtInitializer_VarDecl"
            }
        },

        ForwardClassDeclsInfo {
            .names {
                "SClassFuncDecl",
                "SClassCtorDecl",
                "SClassVarDecl",
            }
        },

        ForwardClassDeclsInfo {
            .names {
                "SStructFuncDecl",
                "SStructCtorDecl",
                "SStructDtorDecl",
                "SStructVarDecl",
            }
        },
        
        ForwardClassDeclsInfo {
            .names {
                "STypeAliasDecl",
                "SClassDecl",
                "SStructDecl",
                "SEnumDecl",
                "STraitDecl",
                "SImplTraitDecl",
                "SGlobalFuncDecl",
                "SNamespaceDecl",
                "SScript",
                "SArgument",
                "SArguments"
            }
        },

        // 여기에 신규 ForwardClassDeclInfo 추가
        EnumInfo {
            .name = "SAccessModifier",
            .cases = { "Public", "Protected", "Private"}
        },

        EnumInfo {
            .name = "SBinaryOpKind",
            .cases {
                "Multiply", "Divide", "Modulo",
                "Add", "Subtract",
                "LessThan", "GreaterThan", "LessThanOrEqual", "GreaterThanOrEqual",
                "Equal", "NotEqual",
                "Assign",
            }
        },

        EnumInfo {
            .name = "SUnaryOpKind",
            .cases {
                "PostfixInc", "PostfixDec",
                "Minus", "LogicalNot", "PrefixInc", "PrefixDec",
                "Ref", "Deref", // &, *, local인지 box인지는 분석을 통해서 알아내게 된다
            }
        },

        EnumInfo{
            .name = "SParamModifier",
            .cases { "In", "Move", "Forward", "Out", "Params" }
        },

        EnumInfo{
            .name = "SArgModifier",
            .cases { "Ref", "Move", "Forward", "Out", "Params" }
        },

        ClassInfo {
            .name = "SSyntax",
            .bHasVirtualDestructor = true
        },

        ClassInfo {
            .name = "SArgument",
            .memberInfos {
                {.type = "std::optional<SArgModifier>", .memberVarName = "o_modifier", .getterName = "GetModifier" },
                {.type = "SExp*", .memberVarName = "exp", .getterName = "GetExp" },
            },
            .extraCtors {
                "SYNTAX_API SArgument(SExp* exp);"
            }
        },

        ClassInfo {
            .name = "SArguments",
            .memberInfos {
                { .type = "std::vector<SArgument*>", .memberVarName = "items", .getterName = "GetItems" },
            }
        },

        ClassInfo {
            .name = "SLambdaExpParam",
            .memberInfos {
                {.type="std::optional<SParamModifier>", .memberVarName="o_paramModifier", .getterName="GetParamModifier" },
                {.type = "STypeExp*", .memberVarName = "type", .getterName = "GetType" },
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" },
            },
        },

        StructInfo{
            .name = "SVarDeclElementInit_Uninit",
            .memberInfos{
            },
        },

        StructInfo{
            .name = "SVarDeclElementInit_Exp",
            .memberInfos{
                {.type = "SExp*", .name = "exp", .bUseMove = false},
            },
        },

        StructInfo{ 
            .name = "SVarDeclElementInit_Move",
            .memberInfos{ 
                {.type = "SExp*", .name = "exp", .bUseMove = false},
            },
        },

        VariantInfo{
            .name = "SVarDeclElementInit",
            .argName = "init",
            .memberNames {
                "SVarDeclElementInit_Uninit",
                "SVarDeclElementInit_Exp",
                "SVarDeclElementInit_Move"
            }
        },

        // SVarDeclElement
        ClassInfo {
            .name = "SVarDeclElement",
            .memberInfos {
                {.type = "std::string", .memberVarName = "varName", .getterName = "GetVarName" },
                {.type = "SVarDeclElementInit", .memberVarName = "init", .getterName = "GetInit" }
            },
        },

        // SVarDecl
        ClassInfo{
            .name = "SVarDecl",
            .memberInfos {
                {.type = "SVarDeclType*", .memberVarName = "type", .getterName = "GetType" },
                {.type = "std::vector<SVarDeclElement>", .memberVarName = "elements", .getterName = "GetElements" }
            },
        },

        // STypeParam
        ClassInfo {
            .name = "STypeParam",
            .memberInfos {
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" },
            },
        },

        // SFuncParam
        ClassInfo {
            .name = "SFuncParam",
            .memberInfos {
                {.type = "std::optional<SParamModifier>", .memberVarName = "o_modifier", .getterName = "GetModifier"},
                {.type = "bool", .memberVarName = "bRef", .getterName = "IsRef" },
                {.type = "STypeExp*", .memberVarName = "type", .getterName = "GetType" },
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" }
            },
        },

        // SFuncReturn
        StructInfo{
            .name = "SFuncReturn_Normal",
            .memberInfos{
                {.type = "STypeExp*", .name = "type", .bUseMove = false},
            },
        },

        StructInfo{
            .name = "SFuncReturn_Opaque",
            .memberInfos{
                {.type = "STypeExp*", .name = "type", .bUseMove = false},
            },
        },

        VariantInfo{
            .name = "SFuncReturn",
            .argName = "funcRet",
            .memberNames {
                "SFuncReturn_Normal",
                "SFuncReturn_Opaque"
            }
        },

        // Variants 
        #pragma region VariantInterfaceInfo
        VariantInterfaceInfo {
            .name = "SStmt",
            .o_base = "SSyntax",
            .argName = "stmt",
            .members {
                "SStmt_Command",
                "SStmt_VarDecl",
                "SStmt_If",
                "SStmt_For",
                "SStmt_While",
                "SStmt_Switch",
                "SStmt_Continue",
                "SStmt_Break",
                "SStmt_Leave",
                "SStmt_Return",
                "SStmt_Block",
                "SStmt_Blank",
                "SStmt_Exp",
                "SStmt_Task",
                "SStmt_Await",
                "SStmt_Async",
                "SStmt_Foreach",
                "SStmt_Yield",
                "SStmt_Directive"
            }
        },

        VariantInterfaceInfo {
            .name = "SExp",
            .o_base = "SSyntax",
            .argName = "exp",
            .members {
                "SExp_Identifier",
                "SExp_String",
                "SExp_IntLiteral",
                "SExp_BoolLiteral",
                "SExp_NullLiteral",
                "SExp_BinaryOp",
                "SExp_UnaryOp",
                "SExp_Call",
                "SExp_Lambda",
                "SExp_Indexer",
                "SExp_Member",
                "SExp_List",
                "SExp_New",
                "SExp_Shared",
                "SExp_Is",
                "SExp_As",
                "SExp_Inline",
            }
        },

        VariantInterfaceInfo {
            .name = "STypeExp",
            .o_base = "SSyntax",
            .argName = "typeExp",
            .members {
                "STypeExp_Id",
                "STypeExp_Member",
                "STypeExp_Nullable",
                "STypeExp_Shared",
                "STypeExp_Box",
                "STypeExp_Ptr",
                "STypeExp_Local"
            }
        },

        VariantInterfaceInfo {
            .name = "SStringExpElement",
            .o_base = "SSyntax",
            .argName = "elem",
            .members {
                "SStringExpElement_Text",
                "SStringExpElement_Exp"
            }
        },

        VariantInterfaceInfo {
            .name = "SLambdaExpBody",
            .o_base = "SSyntax",
            .argName = "body",
            .members {
                "SLambdaExpBody_Stmts",
                "SLambdaExpBody_Exp"
            }
        },

        VariantInterfaceInfo {
            .name = "SEmbeddableStmt",
            .o_base = "SSyntax",
            .argName = "stmt",
            .members {
                "SEmbeddableStmt_Single",
                "SEmbeddableStmt_Block"
            }
        },

        VariantInterfaceInfo {
            .name = "SForStmtInitializer",
            .o_base = "SSyntax",
            .argName = "initializer",
            .members {
                "SForStmtInitializer_Exp",
                "SForStmtInitializer_VarDecl"
            }
        },

        // SClassMemberDecl
        VariantInfo {
            .name = "SClassMemberDecl",
            .argName = "decl",
            .memberNames {
                "STypeAliasDecl*",
                "SClassDecl*",
                "SStructDecl*",
                "SEnumDecl*",
                "STraitDecl*",
                "SImplTraitDecl*",
                "SClassFuncDecl*",
                "SClassCtorDecl*",
                "SClassVarDecl*",
            }
        },

        VariantInfo{
            .name = "SStructMemberDecl",
            .argName = "decl",
            .memberNames {
                "STypeAliasDecl*",
                "SClassDecl*",
                "SStructDecl*",
                "SEnumDecl*",
                "STraitDecl*",
                "SImplTraitDecl*",
                "SStructFuncDecl*",
                "SStructCtorDecl*",
                "SStructDtorDecl*",
                "SStructVarDecl*",
            }
        },

        VariantInfo{
            .name = "SNamespaceDeclElement",
            .argName = "elem",
            .memberNames {
                "SGlobalFuncDecl*",
                "SNamespaceDecl*",
                "STypeAliasDecl*",
                "SClassDecl*",
                "SStructDecl*",
                "SEnumDecl*",
                "STraitDecl*",
                "SImplTraitDecl*",
            }
        },

        VariantInfo{
            .name = "SScriptElement",
            .argName = "elem",
            .memberNames {
                "SNamespaceDecl*",
                "SGlobalFuncDecl*",
                "STypeAliasDecl*",
                "SClassDecl*",
                "SStructDecl*",
                "SEnumDecl*",
                "STraitDecl*",
                "SImplTraitDecl*",
            }
        },

        VariantInterfaceInfo{
            .name = "SVarDeclType",
            .o_base = "SSyntax",
            .argName = "type",
            .members {
                "SVarDeclType_Var",
                "SVarDeclType_VarRef",
                "SVarDeclType_Ref",
                "SVarDeclType_Normal"
            }
        },

        // 여기에 신규 VariantInterfaceInfo 추가
        #pragma endregion VariantInterfaceInfo

        #pragma region SExps
        ClassInfo {
            .name = "SExp_Identifier",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "std::string", .memberVarName = "value", .getterName = "GetValue" },
                {.type = "std::vector<STypeExp*>", .memberVarName = "typeArgs", .getterName = "GetTypeArgs" },
            },
            .extraCtors {
                "SExp_Identifier(std::string value) : SExp_Identifier(move(value), {}) { }"
            }
        },

        ClassInfo {
            .name = "SExp_String",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "std::vector<SStringExpElement*>", .memberVarName = "elements", .getterName = "GetElements" },
            },
            .extraCtors {
                "SYNTAX_API SExp_String(std::string&& str, SFactory& factory);"
            }
        },

        ClassInfo {
            .name = "SExp_IntLiteral",
            .variantInterfaces { "SExp" },
            .memberInfos {
                { .type = "int", .memberVarName = "value", .getterName = "GetValue" },
            },
        },

        ClassInfo {
            .name = "SExp_BoolLiteral",
            .variantInterfaces { "SExp" },
            .memberInfos {
                { .type = "bool", .memberVarName = "value", .getterName = "GetValue" },
            },
        },

        ClassInfo {
            .name = "SExp_NullLiteral",
            .variantInterfaces { "SExp" },
            .memberInfos { },
        },

        ClassInfo {
            .name = "SExp_List",
            .variantInterfaces { "SExp" },
            .memberInfos {
                { .type = "std::vector<SExp*>", .memberVarName = "elements", .getterName = "GetElements" },
            },
        },

        ClassInfo {
            .name = "SExp_New",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "type", .getterName = "GetType" },
                {.type = "SArguments*", .memberVarName = "args", .getterName = "GetArgs" },
            },
        },

        ClassInfo {
            .name = "SExp_BinaryOp",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "SBinaryOpKind", .memberVarName = "kind", .getterName = "GetKind" },
                {.type = "SExp*", .memberVarName = "operand0", .getterName = "GetOperand0" },
                {.type = "SExp*", .memberVarName = "operand1", .getterName = "GetOperand1" },
            },
        },

        ClassInfo {
            .name = "SExp_UnaryOp",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "SUnaryOpKind", .memberVarName = "kind", .getterName = "GetKind" },
                {.type = "SExp*", .memberVarName = "operand", .getterName = "GetOperand" },
            },
        },

        ClassInfo {
            .name = "SExp_Call",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "SExp*", .memberVarName = "callable", .getterName = "GetCallable" },
                {.type = "SArguments*", .memberVarName = "args", .getterName = "GetArgs" },
            },
        },

        ClassInfo {
            .name = "SExp_Lambda",
            .variantInterfaces { "SExp" },
            .memberInfos {
                { .type = "std::vector<SLambdaExpParam>", .memberVarName = "params", .getterName = "GetParams" },
                { .type = "SLambdaExpBody*", .memberVarName = "body", .getterName = "GetBody" },
            },
        },

        ClassInfo {
            .name = "SExp_Indexer",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "SExp*", .memberVarName = "obj", .getterName = "GetObject" },
                {.type = "SExp*", .memberVarName = "index", .getterName = "GetIndex" },
            },
        },

        ClassInfo {
            .name = "SExp_Member",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "SExp*", .memberVarName = "base", .getterName = "GetBase" },
                {.type = "std::string", .memberVarName = "memberName", .getterName = "GetMemberName" },
                {.type = "std::vector<STypeExp*>", .memberVarName = "memberTypeArgs", .getterName = "GetMemberTypeArgs" },
            },
            .extraCtors {
                "SYNTAX_API SExp_Member(SExp* base, std::string&& name);"
            }
        },
        
        ClassInfo {
            .name = "SExp_Shared",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "SExp*", .memberVarName = "innerExp", .getterName = "GetInnerExp" },
            },
        },

        ClassInfo {
            .name = "SExp_Is",
            .variantInterfaces{ "SExp" },
            .memberInfos{
                {.type = "SExp*", .memberVarName = "exp", .getterName = "GetExp" },
                {.type = "STypeExp*", .memberVarName = "type", .getterName = "GetType" },
                {.type = "std::optional<std::string>", .memberVarName = "o_bindName", .getterName = "GetBindName" },
            },
        },

        ClassInfo {
            .name = "SExp_As",
            .variantInterfaces { "SExp" },
            .memberInfos{
                {.type = "SExp*", .memberVarName = "exp", .getterName = "GetExp" },
                {.type = "STypeExp*", .memberVarName = "type", .getterName = "GetType" },
            },
        },

        ClassInfo{
            .name = "SExp_Inline",
            .variantInterfaces { "SExp" },
            .memberInfos {
                {.type = "std::vector<SStmt*>", .memberVarName = "stmts", .getterName = "GetStmts" },
                {.type = "SExp*", .memberVarName = "o_finalExp", .getterName = "GetFinalExp" },
            },
        },

        #pragma endregion SExps

        #pragma region TypeExps

        
        ClassInfo {
            .name = "STypeExp_Id",
            .variantInterfaces { "STypeExp" },
            .memberInfos {
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                {.type = "std::vector<STypeExp*>", .memberVarName = "typeArgs", .getterName = "GetTypeArgs" },
            },
            .extraCtors {
                "SYNTAX_API STypeExp_Id(std::string&& name);"
            }
        },

        // STypeExp_Member(STypeExp typeExp, std::string name, std::vector<STypeExp*> typeArgs);
        ClassInfo {
            .name = "STypeExp_Member",
            .variantInterfaces { "STypeExp" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "parentType", .getterName = "GetParentType" },
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                {.type = "std::vector<STypeExp*>", .memberVarName = "typeArgs", .getterName = "GetTypeArgs" },
            },
        },

        // STypeExp_Nullable(STypeExp typeExp)
        ClassInfo {
            .name = "STypeExp_Nullable",
            .variantInterfaces { "STypeExp" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "innerType", .getterName = "GetInnerType" },
            },
        },

        // STypeExp_Shared(STypeExp typeExp)
        ClassInfo{
            .name = "STypeExp_Shared",
            .variantInterfaces { "STypeExp" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "innerType", .getterName = "GetInnerType" },
            },
        },

        ClassInfo{
            .name = "STypeExp_Box",
            .variantInterfaces { "STypeExp" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "innerType", .getterName = "GetInnerType" },
            },
        },

        // STypeExp_Ptr(STypeExp typeExp)
        ClassInfo {
            .name = "STypeExp_Ptr",
            .variantInterfaces { "STypeExp" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "innerType", .getterName = "GetInnerType" },
            },
        },

        // STypeExp_Local(STypeExp typeExp)
        ClassInfo {
            .name = "STypeExp_Local",
            .variantInterfaces { "STypeExp" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "innerType", .getterName = "GetInnerType" },
            },
        },

        // SVarDeclType
        EnumInfo{
            .name = "SVarDeclType_VarKind",
            .cases = { "Normal", "Ptr", "Nullable", "Shared", "Box", "Local"}
        },

        ClassInfo{
            .name = "SVarDeclType_Var",
            .variantInterfaces { "SVarDeclType" },
            .memberInfos {
                {.type = "SVarDeclType_VarKind", .memberVarName = "kind", .getterName = "GetKind"},
            },
        },

        ClassInfo{
            .name = "SVarDeclType_VarRef",
            .variantInterfaces { "SVarDeclType" },
            .memberInfos { 
            },
        },

        ClassInfo{
            .name = "SVarDeclType_Ref",
            .variantInterfaces { "SVarDeclType" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "typeExp", .getterName = "GetTypeExp"},
            },
        },

        ClassInfo{
            .name = "SVarDeclType_Normal",
            .variantInterfaces { "SVarDeclType" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "typeExp", .getterName = "GetTypeExp"},
            },
        },

        #pragma endregion STypeExps

        #pragma region SStringExpElements

        ClassInfo {
            .name = "SStringExpElement_Text",
            .variantInterfaces { "SStringExpElement" },
            .memberInfos {
                {.type = "std::string", .memberVarName = "text", .getterName = "GetText" },
            },
        },

        ClassInfo {
            .name = "SStringExpElement_Exp",
            .variantInterfaces { "SStringExpElement" },
            .memberInfos {
                {.type = "SExp*", .memberVarName = "exp", .getterName = "GetExp" },
            },
        },
        #pragma endregion SStringExpElements

        #pragma region SLambdaExpBodys
        
        ClassInfo {
            .name = "SLambdaExpBody_Stmts",
            .variantInterfaces { "SLambdaExpBody" },
            .memberInfos {
                { .type = "std::vector<SStmt*>", .memberVarName = "stmts", .getterName = "GetStmts" }
            },
        },

        ClassInfo {
            .name = "SLambdaExpBody_Exp",
            .variantInterfaces { "SLambdaExpBody" },
            .memberInfos = {
                { .type = "SExp*", .memberVarName = "exp", .getterName = "GetExp" }
            },
        },
        #pragma endregion SLambdaExpBodys

        #pragma region SEmbeddableStmts

        // SEmbeddableStmt_Single(SStmt* stmt), SStmt에 depends
        ClassInfo {
            .name = "SEmbeddableStmt_Single",
            .variantInterfaces { "SEmbeddableStmt" },
            .memberInfos {
                { .type = "SStmt*", .memberVarName = "stmt", .getterName = "GetStmt" },
            },
        },

        // SEmbeddableStmt_Block(std::vector<SStmt*> stmts)
        ClassInfo {
            .name = "SEmbeddableStmt_Block",
            .variantInterfaces { "SEmbeddableStmt" },
            .memberInfos {
                {.type = "std::vector<SStmt*>", .memberVarName = "stmts", .getterName = "GetStmts" },
            },
        },

        #pragma endregion SEmbeddableStmts

        #pragma region SForStmtInitializer
        
        ClassInfo {
            .name = "SForStmtInitializer_Exp",
            .variantInterfaces { "SForStmtInitializer" },
            .memberInfos {
                {.type = "SExp*", .memberVarName = "exp", .getterName = "GetExp" }
            },
        },

        ClassInfo {
            .name = "SForStmtInitializer_VarDecl",
            .variantInterfaces { "SForStmtInitializer" },
            .memberInfos {
                {.type = "SVarDecl", .memberVarName = "varDecl", .getterName = "GetVarDecl" }
            },
        },

        #pragma endregion SForStmtInitializer

        #pragma region SStmts

        // SStmt_Command(std::vector<SExp_String> commands)
        ClassInfo {
            .name = "SStmt_Command",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "std::vector<SExp_String*>", .memberVarName = "commands", .getterName = "GetCommands" },
            },
        },

        // SStmt_VarDecl(SVarDecl varDecl)
        ClassInfo {
            .name = "SStmt_VarDecl",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "SVarDecl", .memberVarName = "varDecl", .getterName = "GetVarDecl" },
            },
        },

        // SStmt_Continue
        ClassInfo {
            .name = "SStmt_Continue",
            .variantInterfaces { "SStmt" },            
            .memberInfos {
                {.type = "std::optional<std::string>", .memberVarName = "o_label", .getterName = "GetLabel" },
            },
        },

        // SStmt_Break
        ClassInfo {
            .name = "SStmt_Break",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "std::optional<std::string>", .memberVarName = "o_label", .getterName = "GetLabel" },
            },
        },

        // SStmt_Block(std::vector<SStmt*> stmts)
        ClassInfo {
            .name = "SStmt_Block",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "std::vector<SStmt*>", .memberVarName = "stmts", .getterName = "GetStmts" },
            },
        },

        // SStmt_Blank
            ClassInfo {
                .name = "SStmt_Blank",
                .variantInterfaces { "SStmt" },
                .memberInfos {},
        },

        // SStmt_Task(std::vector<SStmt*> body)
        ClassInfo {
            .name = "SStmt_Task",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody" },
            },
        },

        // SStmt_Await(std::vector<SStmt*> body);
        ClassInfo {
            .name = "SStmt_Await",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody" },
            },
        },

        // SStmt_Async(std::vector<SStmt*> body);
            ClassInfo {
                .name = "SStmt_Async",
                .variantInterfaces { "SStmt" },
                .memberInfos {
                    {.type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody" },
                },
        },

        // SStmt_Directive(std::u32string name, std::vector<SExp*> args)
        ClassInfo {
            .name = "SStmt_Directive",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                { .type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                { .type = "std::vector<SExp*>", .memberVarName = "args", .getterName = "GetArgs" },
            },
        },

        // SStmt_If(SExp cond, SEmbeddableStmt body, SEmbeddableStmt* elseBody)
        ClassInfo {
            .name = "SStmt_If",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                { .type = "SExp*", .memberVarName = "cond", .getterName = "GetCond" },
                { .type = "SEmbeddableStmt*", .memberVarName = "body", .getterName = "GetBody" },
                { .type = "SEmbeddableStmt*", .memberVarName = "elseBody", .getterName = "GetElseBody" },
            },
        },

        // SStmt_For(SForStmtInitializer* initializer, 
        //      SExp* condExp, 
        //      SExp* continueExp, 
        //      SEmbeddableStmt body);
        ClassInfo {
            .name = "SStmt_For",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "std::optional<std::string>", .memberVarName = "o_label", .getterName = "GetLabel" },
                {.type = "SForStmtInitializer*", .memberVarName = "initializer", .getterName = "GetInitializer" },
                {.type = "SExp*", .memberVarName = "cond", .getterName = "GetCond" },
                {.type = "SExp*", .memberVarName = "cont", .getterName = "GetCont" },
                {.type = "SEmbeddableStmt*", .memberVarName = "body", .getterName = "GetBody" },
            },
        },

        ClassInfo{
            .name = "SStmt_While",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "std::optional<std::string>", .memberVarName = "o_label", .getterName = "GetLabel" },
                {.type = "SExp*", .memberVarName = "cond", .getterName = "GetCond" },
                {.type = "SEmbeddableStmt*", .memberVarName = "body", .getterName = "GetBody" },
            },
        },

        ClassInfo{
            .name = "SStmt_Switch",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "std::optional<std::string>", .memberVarName = "o_label", .getterName = "GetLabel" },
                {.type = "SExp*", .memberVarName = "value", .getterName = "GetValue" }
            },
        },

        ClassInfo{
            .name = "SStmt_Leave",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "std::optional<std::string>", .memberVarName = "o_label", .getterName = "GetLabel" },
                {.type = "SExp*", .memberVarName = "value", .getterName = "GetValue" },
            },
        },

        ClassInfo {
            .name = "SStmt_Return",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "SExp*", .memberVarName = "value", .getterName = "GetValue" },
            },
        },

        // SStmt_Exp(SExp exp)
        ClassInfo {
            .name = "SStmt_Exp",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "SExp*", .memberVarName = "exp", .getterName = "GetExp" },
            },
        },

        // SStmt_Foreach(STypeExp type, std::u32string varName, SExp enumerable, SEmbeddableStmt body);
        ClassInfo {
            .name = "SStmt_Foreach",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "STypeExp*", .memberVarName = "type", .getterName = "GetType" },
                {.type = "std::string", .memberVarName = "varName", .getterName = "GetVarName" },
                {.type = "SExp*", .memberVarName = "enumerable", .getterName = "GetEnumerable" },
                {.type = "SEmbeddableStmt*", .memberVarName = "body", .getterName = "GetBody" },
            },
        },

        // SStmt_Yield(SExp value)
        ClassInfo {
            .name = "SStmt_Yield",
            .variantInterfaces { "SStmt" },
            .memberInfos {
                {.type = "SExp*", .memberVarName = "value", .getterName = "GetValue" },
            },
        },

        #pragma endregion SStmts
        
        // SGlobalFuncDecl
        ClassInfo{
            .name = "SGlobalFuncDecl",
            .o_base = "SSyntax",
            .memberInfos{
                {.type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier"},
                {.type = "bool", .memberVarName = "bSequence", .getterName = "IsSequence"}, // seq 함수인가
                {.type = "SFuncReturn", .memberVarName = "funcRet", .getterName = "GetFuncReturn"},
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName"},
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams"},
                {.type = "std::vector<SFuncParam>", .memberVarName = "parameters", .getterName = "GetParameters"},
                {.type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody"},
            },
        },

        ClassInfo{
            .name = "STypeAliasDecl",
            .o_base = "SSyntax",
            .memberInfos{
                {.type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier"},
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName"},
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams"},
                {.type = "STypeExp*", .memberVarName = "targetType", .getterName = "GetTargetType"},
            }
        },

        #pragma region SClassDecls
        // SClassDecl
        ClassInfo {
            .name = "SClassDecl",
            .o_base = "SSyntax",
            .memberInfos {
                {.type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier" },
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams" },
                {.type = "std::vector<STypeExp*>", .memberVarName = "baseTypes", .getterName = "GetBaseTypes" },
                {.type = "std::vector<SClassMemberDecl>", .memberVarName = "memberDecls", .getterName = "GetMemberDecls" },
            },
        },

        // SClassFuncDecl
        ClassInfo {
            .name = "SClassFuncDecl",
            .o_base = "SSyntax",
            .memberInfos {
                {.type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier"},
                {.type = "bool", .memberVarName = "bStatic", .getterName = "IsStatic"},
                {.type = "bool", .memberVarName = "bSequence", .getterName = "IsSequence"},
                {.type = "SFuncReturn", .memberVarName = "funcRet", .getterName = "GetFuncReturn"},
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName"},
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams"},
                {.type = "std::vector<SFuncParam>", .memberVarName = "parameters", .getterName = "GetParameters"},
                {.type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody"},
            },
        },

        // SClassCtorDecl
        ClassInfo {
            .name = "SClassCtorDecl",
            .o_base = "SSyntax",
            .memberInfos {
                { .type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier" },
                { .type = "std::vector<SFuncParam>", .memberVarName = "parameters", .getterName = "GetParameters" },
                { .type = "SArguments*", .memberVarName = "baseArgs", .getterName = "GetBaseArgs" },
                { .type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody" },
            },
        },

        // SClassVarDecl
        ClassInfo {
            .name = "SClassVarDecl",
            .o_base = "SSyntax",
            .memberInfos {
                { .type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier" },
                { .type = "STypeExp*", .memberVarName = "varType", .getterName = "GetVarType" },
                { .type = "std::vector<std::string>", .memberVarName = "varNames", .getterName = "GetVarNames" },
            },
        },

        #pragma endregion ClassDecls

        #pragma region StructDecls

        // SStructDecl
        ClassInfo {
            .name = "SStructDecl",
            .o_base = "SSyntax",
            .memberInfos {
                {.type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier" },
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams" },
                {.type = "std::vector<STypeExp*>", .memberVarName = "traits", .getterName = "GetTraits" },
                {.type = "std::vector<SStructMemberDecl>", .memberVarName = "memberDecls", .getterName = "GetMemberDecls" },
            },
        },

        // SStructFuncDecl
        ClassInfo {
            .name = "SStructFuncDecl",
            .o_base = "SSyntax",
            .memberInfos {
                {.type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAcessModifier"},
                {.type = "bool", .memberVarName = "bStatic", .getterName = "IsStatic"},
                {.type = "bool", .memberVarName = "bSequence", .getterName = "IsSequence"}, // seq 함수인  
                {.type = "SFuncReturn", .memberVarName = "funcRet", .getterName = "GetFuncReturn"},
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName"},
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams"},
                {.type = "std::vector<SFuncParam>", .memberVarName = "parameters", .getterName = "GetParameters"},
                {.type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody"},
            },
        },

        // SStructCtorDecl
        ClassInfo {
            .name = "SStructCtorDecl",
            .o_base = "SSyntax",
            .memberInfos {
                { .type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier" },
                { .type = "std::vector<SFuncParam>", .memberVarName = "parameters", .getterName = "GetParameters" },
                { .type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody" },
            },
        },

        ClassInfo{
            .name = "SStructDtorDecl",
            .o_base = "SSyntax",
            .memberInfos {
                {.type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier" },
                {.type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody" },
            },
        },

        // SStructVarDecl
        ClassInfo {
            .name = "SStructVarDecl",
            .o_base = "SSyntax",
            .memberInfos {
                { .type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier" },
                { .type = "STypeExp*", .memberVarName = "varType", .getterName = "GetVarType" },
                { .type = "std::vector<std::string>", .memberVarName = "varNames", .getterName = "GetVarNames" },
            },
        },
        
        #pragma endregion SStructDecls

        #pragma region SEnumDecl

        // SEnumElemVarDecl
        ClassInfo {
            .name = "SEnumElemVarDecl",
            .o_base = "SSyntax",
            .memberInfos {
                { .type = "STypeExp*", .memberVarName = "type", .getterName = "GetType" },
                { .type = "std::string", .memberVarName = "name", .getterName = "GetName" },
            },
        },

        // SEnumElemDecl
        ClassInfo {
            .name = "SEnumElemDecl",
            .o_base = "SSyntax",
            .memberInfos {
                { .type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                { .type = "std::vector<SEnumElemVarDecl*>", .memberVarName = "vars", .getterName = "GetVars" },
            },
        },

        // SEnumDecl
        ClassInfo {
            .name = "SEnumDecl",
            .o_base = "SSyntax",
            .memberInfos {
                { .type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier" },
                { .type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                { .type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams" },
                { .type = "std::vector<SEnumElemDecl*>", .memberVarName = "elements", .getterName = "GetElements" },
            },
        },

        #pragma endregion SEnumDecl

        #pragma region STraitDecl

        ClassInfo{
            .name = "STraitTypeDecl",
            .o_base = "SSyntax",
            .memberInfos {
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName"},
                {.type = "std::vector<STypeExp*>", .memberVarName = "traits", .getterName = "GetTraits"},
            },
        },

        ClassInfo {
            .name = "STraitFuncDecl",
            .o_base = "SSyntax",
            .memberInfos {
                {.type = "bool", .memberVarName = "bStatic", .getterName = "IsStatic"},
                {.type = "SFuncReturn", .memberVarName = "funcRet", .getterName = "GetFuncReturn"},
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName"},
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams"},
                {.type = "std::vector<SFuncParam>", .memberVarName = "parameters", .getterName = "GetParameters"},
            },
        },

        VariantInfo{
            .name = "STraitMemberDecl",
            .argName = "memberDecl",
            .memberNames { 
                "STraitTypeDecl*",
                "STraitFuncDecl*" 
            }
        },

        ClassInfo{
            .name = "STraitDecl",
            .o_base = "SSyntax",
            .memberInfos{
                {.type = "std::optional<SAccessModifier>", .memberVarName = "accessModifier", .getterName = "GetAccessModifier" },
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams" },
                {.type = "std::vector<STraitMemberDecl>", .memberVarName = "memberDecls", .getterName = "GetMemberDecls" },
            },
        },

        #pragma endregion STraitDecl

        #pragma region SImplTraitDecl

        ClassInfo{
            .name = "SImplTraitFuncDecl",
            .o_base = "SSyntax",
            .memberInfos {
                {.type = "bool", .memberVarName = "bStatic", .getterName = "IsStatic" },
                {.type = "bool", .memberVarName = "bSequence", .getterName = "IsSequence" },
                {.type = "SFuncReturn", .memberVarName = "funcReturn", .getterName = "GetFuncReturn" },
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams" },
                {.type = "std::vector<SFuncParam>", .memberVarName = "parameters", .getterName = "GetParameters" },
                {.type = "std::vector<SStmt*>", .memberVarName = "body", .getterName = "GetBody"},
            },
        },

        VariantInfo{
            .name = "SImplTraitMemberDecl",
            .argName = "memberDecl",
            .memberNames { "SImplTraitFuncDecl*" }
        },

        ClassInfo{
            .name = "SImplTraitDecl",
            .o_base = "SSyntax",
            .memberInfos{
                {.type = "std::string", .memberVarName = "name", .getterName = "GetName" },
                {.type = "std::vector<STypeParam>", .memberVarName = "typeParams", .getterName = "GetTypeParams" },
                {.type = "STypeExp*", .memberVarName = "trait", .getterName = "GetTrait" },
                {.type = "std::vector<SImplTraitMemberDecl>", .memberVarName = "memberDecls", .getterName = "GetMemberDecls" },
            },
        },

        #pragma endregion SImplTraitDecl
        
        // SNamespaceDecl
        ClassInfo {
            .name = "SNamespaceDecl",
            .o_base = "SSyntax",
            .memberInfos{
                { .type = "std::vector<std::string>", .memberVarName = "names", .getterName = "GetNames" },
                { .type = "std::vector<SNamespaceDeclElement>", .memberVarName = "elements", .getterName = "GetElements" }
            },
        },
        
        // Script
        ClassInfo {
            .name = "SScript",
            .o_base = "SSyntax",
            .memberInfos {
                { .type = "std::vector<SScriptElement>", .memberVarName = "elements", .getterName = "GetElements" },
            },
        },
    };

    GenerateItems(commonInfo, hStream, cppStream, itemInfos);

    
    

    // footer(close namespaces)
    hStream << endl << '}' << endl;
    cppStream << '}' << endl;

    WriteAll(hPath, hStream.str());
    WriteAll(cppPath, cppStream.str());
}

} // namespace Citron