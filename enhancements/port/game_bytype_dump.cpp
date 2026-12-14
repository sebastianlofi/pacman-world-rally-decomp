// Clang plugin for game_bytype.py: the types the game's functions take or return BY VALUE that the demangled name
// does not classify (enums, classes, structs, unions), with what the native 64-bit ABIs make of them. The link
// report (game_link_report.py) reads the generated list (game_bytype.tsv) to decide whether a bridge alias / wrapper
// may pass such a type as an integer: only an enum or an integer-classified trivial record of at most 4 bytes.
//
// One line per type and translation unit, appended to the file given by -plugin-arg-game_bytype -Xclang out=<file>:
//   <typeinfo-name mangling>  <kind: enum | record>  <size in bytes>  <class>  <declaration file:line>
//   =<typedef name>           typedef <enum | record | int | float | pointer>  <size>  <class>  <file:line>
// class: for an enum (or a typedef'd integer) its signedness (s / u); for a record
//   E  empty (C++ passes it in no register natively)
//   R  non-trivial for the purposes of calls (copy / move constructor or destructor not trivial): hidden reference
//   M  trivial and larger than 16 bytes (x86-64: copied to the stack; arm64: hidden reference)
//   one letter per eightbyte otherwise: I (INTEGER) / S (SSE), as SysV x86-64 classifies it
// The typeinfo-name mangling (through c++filt) spells the type exactly as c++filt spells it inside a
// demangled function name, which is what the link report sees.
#include "clang/AST/AST.h"
#include "clang/AST/ASTConsumer.h"
#include "clang/AST/Mangle.h"
#include "clang/AST/RecordLayout.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendPluginRegistry.h"
#include "llvm/Support/raw_ostream.h"
#include <set>
#include <string>
#include <vector>

using namespace clang;

namespace {

struct Classifier {
  ASTContext &A;
  explicit Classifier(ASTContext &a) : A(a) {}

  void classify(QualType T, uint64_t base, std::vector<int> &cls) {   // 0 none, 1 INTEGER, 2 SSE
    T = T.getCanonicalType();
    if (const auto *AT = A.getAsConstantArrayType(T)) {
      uint64_t es = A.getTypeSize(AT->getElementType()) / 8;
      for (uint64_t i = 0; i < AT->getSize().getZExtValue(); i++) classify(AT->getElementType(), base + i * es, cls);
      return;
    }
    if (const auto *RT = T->getAs<RecordType>()) {
      const RecordDecl *RD = RT->getDecl()->getDefinition();
      if (!RD) return;
      const ASTRecordLayout &L = A.getASTRecordLayout(RD);
      if (const auto *CX = dyn_cast<CXXRecordDecl>(RD)) {
        for (const auto &B : CX->bases()) {
          const CXXRecordDecl *BD = B.getType()->getAsCXXRecordDecl();
          if (BD && !B.isVirtual()) classify(B.getType(), base + L.getBaseClassOffset(BD).getQuantity(), cls);
        }
        if (CX->isDynamicClass()) { size_t k = base / 8; if (k < cls.size()) cls[k] = 1; }
      }
      unsigned i = 0;
      for (const FieldDecl *F : RD->fields()) {
        uint64_t off = base + L.getFieldOffset(i++) / 8;
        if (F->isBitField()) { size_t k = off / 8; if (k < cls.size()) cls[k] = 1; continue; }
        classify(F->getType(), off, cls);
      }
      return;
    }
    size_t k = base / 8;
    if (k >= cls.size()) return;
    if (T->isRealFloatingType()) { if (cls[k] == 0) cls[k] = 2; }
    else cls[k] = 1;
  }
};

class Visitor : public RecursiveASTVisitor<Visitor> {
  ASTContext &A;
  Classifier C;
  std::unique_ptr<MangleContext> MC;
  std::set<std::string> seen;
  llvm::raw_ostream &os;

  std::string loc(const Decl *D) {
    SourceManager &SM = A.getSourceManager();
    PresumedLoc P = SM.getPresumedLoc(SM.getExpansionLoc(D->getLocation()));
    return P.isInvalid() ? "?" : std::string(P.getFilename()) + ":" + std::to_string(P.getLine());
  }

  // (kind, size, class) of a canonical type; kind empty for a type the link report classifies from its name
  bool shape(QualType T, std::string &kind, uint64_t &sz, std::string &c, const Decl *&where) {
    if (const auto *ET = T->getAs<EnumType>()) {
      const EnumDecl *ED = ET->getDecl();
      QualType U = ED->getIntegerType();
      if (U.isNull()) return false;   // an incomplete enum: nothing to say
      kind = "enum"; sz = A.getTypeSize(U) / 8; c = U->isSignedIntegerType() ? "s" : "u"; where = ED;
      return true;
    }
    if (const auto *RT = T->getAs<RecordType>()) {
      const auto *RD = T->getAsCXXRecordDecl();
      const RecordDecl *Def = RT->getDecl()->getDefinition();
      if (!Def) return false;         // incomplete here: another unit records it
      kind = "record"; sz = A.getTypeSize(T) / 8; where = Def;
      if (RD && !RD->canPassInRegisters()) c = "R";
      else if (RD && RD->isEmpty()) c = "E";
      else if (sz > 16) c = "M";
      else {
        std::vector<int> cls((sz + 7) / 8, 0);
        C.classify(T, 0, cls);
        c.clear();
        for (int x : cls) c += x == 2 ? "S" : "I";
      }
      return true;
    }
    return false;
  }

  void emit(const std::string &name, const std::string &kind, uint64_t sz, const std::string &c, const Decl *D) {
    std::string line = name + "\t" + kind + "\t" + std::to_string(sz) + "\t" + c + "\t" + loc(D);
    if (seen.insert(line).second) os << line << "\n";
  }

  void note(QualType W) {
    if (W.isNull() || W->isDependentType()) return;
    // a typedef as written (an extern "C" declaration's parameter: the link report reads its name from the source)
    for (QualType S = W; const auto *TT = S->getAs<TypedefType>(); S = TT->getDecl()->getUnderlyingType()) {
      const TypedefNameDecl *TD = TT->getDecl();
      if (TD->getDeclContext()->isDependentContext()) break;
      QualType T = TD->getUnderlyingType().getCanonicalType().getUnqualifiedType();
      std::string kind, c;
      uint64_t sz = 0;
      const Decl *where = TD;
      if (!shape(T, kind, sz, c, where)) {
        if (T->isIntegerType()) { kind = "int"; sz = A.getTypeSize(T) / 8; c = T->isSignedIntegerType() ? "s" : "u"; }
        else if (T->isRealFloatingType()) { kind = "float"; sz = A.getTypeSize(T) / 8; c = "S"; }
        else if (T->isPointerType() || T->isReferenceType()) { kind = "pointer"; sz = A.getTypeSize(T) / 8; c = "I"; }
        else break;
      }
      emit("=" + TD->getQualifiedNameAsString(), "typedef " + kind, sz, c, TD);
    }
    QualType T = W.getCanonicalType().getUnqualifiedType();
    std::string kind, c;
    uint64_t sz = 0;
    const Decl *where = nullptr;
    if (!shape(T, kind, sz, c, where)) return;
    std::string m;
    llvm::raw_string_ostream ms(m);
    MC->mangleCXXRTTIName(T, ms);
    ms.flush();
    emit(m, kind, sz, c, where);
  }

public:
  Visitor(ASTContext &a, llvm::raw_ostream &o) : A(a), C(a), MC(a.createMangleContext()), os(o) {}
  bool shouldVisitTemplateInstantiations() const { return true; }
  bool VisitFunctionDecl(FunctionDecl *FD) {
    if (FD->isDependentContext()) return true;
    note(FD->getReturnType());
    for (const ParmVarDecl *P : FD->parameters()) note(P->getType());
    return true;
  }
};

class Consumer : public ASTConsumer {
  std::string out;
public:
  explicit Consumer(std::string o) : out(std::move(o)) {}
  void HandleTranslationUnit(ASTContext &A) override {
    std::string buf;
    llvm::raw_string_ostream bs(buf);
    Visitor V(A, bs);
    V.TraverseDecl(A.getTranslationUnitDecl());
    bs.flush();
    std::error_code ec;
    llvm::raw_fd_ostream os(out, ec, llvm::sys::fs::OF_Append | llvm::sys::fs::OF_Text);
    if (ec) { llvm::errs() << "game_bytype: cannot open " << out << "\n"; return; }
    os << buf;
  }
};

class Action : public PluginASTAction {
  std::string out = "game_bytype.raw";
protected:
  std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &, llvm::StringRef) override {
    return std::make_unique<Consumer>(out);
  }
  bool ParseArgs(const CompilerInstance &, const std::vector<std::string> &args) override {
    for (const auto &a : args)
      if (a.rfind("out=", 0) == 0) out = a.substr(4);
    return true;
  }
  ActionType getActionType() override { return AddAfterMainAction; }
};

}  // namespace

static FrontendPluginRegistry::Add<Action> X("game_bytype", "by-value enum / record types of the game's functions");
