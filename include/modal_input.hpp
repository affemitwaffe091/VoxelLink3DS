#pragma once
#include "conduct_review_ui.hpp"
#include "sign_editor_ui.hpp"
#include "hand_book_reader_ui.hpp"
#include "book_editor_ui.hpp"
#include "transfer_prompt_ui.hpp"
#include "server_notice_dialog_ui.hpp"
namespace mc {
// Edge-only modal input, independent of libctru. A newly arrived offer
// suppresses all key edges from the previous screen; a held touch never
// becomes a second confirmation. Capture coordinates only for a touch edge.
struct ModalInput {
    enum Bit : uint16_t {cancel=1,touch=2,up=4,down=8,left=16,right=32,a=64,x=128,y=256,l=512,r=1024};
    uint16_t pressed=0;int tx=-1,ty=-1;
    bool hit(Bit b)const{return (pressed&b)!=0;}
    ConductReviewKey conduct(bool fresh)const{
        if(fresh)return ConductReviewKey::none;
        if(hit(cancel))return ConductReviewKey::decline;
        if(hit(touch))return ConductReviewKey::touch;
        if(hit(left)||hit(up))return ConductReviewKey::previous;
        if(hit(right)||hit(down))return ConductReviewKey::next;
        return hit(a)?ConductReviewKey::review:ConductReviewKey::none;
    }
    TransferPromptKey transfer(bool fresh=false)const{
        if(fresh)return TransferPromptKey::none;
        if(hit(cancel))return TransferPromptKey::decline;
        if(hit(touch))return TransferPromptKey::touch;
        if(hit(x))return TransferPromptKey::toggle_mapping;
        return hit(a)?TransferPromptKey::accept:TransferPromptKey::none;
    }
    SignEditorKey sign(bool fresh)const{
        if(fresh)return SignEditorKey::none;
        if(hit(cancel))return SignEditorKey::cancel;
        if(hit(touch))return SignEditorKey::touch;
        if(hit(up))return SignEditorKey::up;
        if(hit(down))return SignEditorKey::down;
        if(hit(left))return SignEditorKey::left;
        if(hit(right))return SignEditorKey::right;
        if(hit(x))return SignEditorKey::clear;
        if(hit(y))return SignEditorKey::edit;
        return hit(a)?SignEditorKey::review:SignEditorKey::none;
    }
    LecternReaderKey reader(bool fresh)const{
        if(fresh)return LecternReaderKey::none;
        if(hit(cancel))return LecternReaderKey::cancel;
        if(hit(touch))return LecternReaderKey::touch;
        if(hit(up))return LecternReaderKey::up;
        if(hit(down))return LecternReaderKey::down;
        if(hit(left))return LecternReaderKey::left;
        if(hit(right))return LecternReaderKey::right;
        if(hit(l))return LecternReaderKey::scroll_up;
        return hit(r)?LecternReaderKey::scroll_down:LecternReaderKey::none;
    }
    BookEditorKey book(bool typing)const{
        if(hit(cancel))return BookEditorKey::cancel;
        if(hit(touch))return BookEditorKey::touch;
        if(hit(a))return BookEditorKey::save;
        if(hit(x))return typing?BookEditorKey::erase_character:BookEditorKey::edit;
        if(hit(y))return typing?BookEditorKey::newline:BookEditorKey::sign;
        if(hit(left))return BookEditorKey::left;
        if(hit(right))return BookEditorKey::right;
        if(hit(up))return BookEditorKey::up;
        if(hit(down))return BookEditorKey::down;
        if(hit(l))return BookEditorKey::add;
        return hit(r)?BookEditorKey::remove:BookEditorKey::none;
    }
    void notice(ServerNoticeDialogUi& ui,bool fresh)const{
        if(fresh)return;
        if(hit(cancel))ui.input(ServerNoticeDialogAction::escape);
        else if(hit(touch))ui.touch(tx,ty);
        else if(hit(left)||hit(up))ui.input(ServerNoticeDialogAction::previous);
        else if(hit(right)||hit(down))ui.input(ServerNoticeDialogAction::next);
        else if(hit(a))ui.input(ServerNoticeDialogAction::close);
    }
};
}
