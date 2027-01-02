#include "modal_input.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){ModalInput f;f.pressed=ModalInput::a|ModalInput::touch;f.tx=280;f.ty=215;
 assert(f.sign(true)==SignEditorKey::none&&f.conduct(true)==ConductReviewKey::none&&f.reader(true)==LecternReaderKey::none&&f.transfer(true)==TransferPromptKey::none);
 assert(f.sign(false)==SignEditorKey::touch&&f.conduct(false)==ConductReviewKey::touch&&f.book(false)==BookEditorKey::touch);
 f.pressed=ModalInput::a|ModalInput::cancel;assert(f.sign(false)==SignEditorKey::cancel&&f.book(false)==BookEditorKey::cancel&&f.transfer()==TransferPromptKey::decline);
 f.pressed=ModalInput::x;assert(f.book(false)==BookEditorKey::edit&&f.book(true)==BookEditorKey::erase_character);
 f.pressed=ModalInput::y;assert(f.book(false)==BookEditorKey::sign&&f.book(true)==BookEditorKey::newline);
 f.pressed=0;assert(f.sign(false)==SignEditorKey::none&&f.book(false)==BookEditorKey::none);
 puts("Modal input exact edge priority and new-offer confirmation suppression PASS");}
