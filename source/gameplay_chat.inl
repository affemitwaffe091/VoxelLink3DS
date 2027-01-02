// Stable local row tokens for signed server deletion. Never match duplicate
// message text or trust a deletion solely because a client rendered it.
// ClientSession owns verification and signature-to-row mapping.
bool Gameplay::receive_chat(const std::string&s,uint64_t* revision){
    if(!utf8_text(s,1024)||chat_next_revision_==UINT64_MAX)return false;
    if(chat_.size()>=max_chat){chat_.erase(chat_.begin());chat_row_revisions_.erase(chat_row_revisions_.begin());}
    const uint64_t token=++chat_next_revision_;
    chat_.push_back(s);chat_row_revisions_.push_back(token);
    if(revision)*revision=token;
    ++chat_history_revision_;return true;
}
bool Gameplay::delete_chat(uint64_t revision){
    if(!revision)return false;
    auto found=std::find(chat_row_revisions_.begin(),chat_row_revisions_.end(),revision);if(found==chat_row_revisions_.end())return false;
    size_t index=size_t(found-chat_row_revisions_.begin());if(index>=chat_.size())return false;
    chat_[index]="[message deleted by server]";*found=0;++chat_history_revision_;return true;
}
