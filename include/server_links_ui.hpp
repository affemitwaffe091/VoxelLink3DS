#pragma once
#include "server_links_779.hpp"
#include "ui_text.hpp"
#include <algorithm>
namespace mc {
// Inert, explicitly server-provided HTTPS text. No browser, command,
// clipboard transmission, credential interaction or automatic action.
struct ServerLinksUi {
    uint64_t connection=0,revision=UINT64_MAX;bool german=false;
    std::vector<std::string> lines;
    static constexpr size_t page=21;
    void clear(){*this={};}
    static std::string label(const ServerLink779& row,bool de){
        static constexpr const char* english[]={"Report a bug","Community guidelines","Support","Server status","Feedback","Community","Website","Forums","News","Announcements"};
        static constexpr const char* deutsch[]={"Fehler melden","Community-Richtlinien","Hilfe","Serverstatus","Feedback","Community","Website","Forum","Neuigkeiten","Ankündigungen"};
        return row.known_type<10?(de?deutsch[row.known_type]:english[row.known_type]):ui_safe_multiline(row.label,1024);
    }
    void append(std::string_view text){
        size_t start=0;
        do{auto end=text.find('\n',start);if(end==text.npos)end=text.size();auto line=text.substr(start,end-start);
            do{const auto part=ui_prefix(line,49);lines.emplace_back(part);line.remove_prefix(part.size());}while(!line.empty());
            if(end==text.size())break;
            start=end+1;
        }while(start<=text.size());
    }
    void sync(const ServerLinks779& links,uint64_t conn,bool de){
        if(connection==conn&&revision==links.revision&&german==de)return;
        connection=conn;revision=links.revision;german=de;lines.clear();
        lines.emplace_back(de?"Serverlinks: Nur Text, nicht geprüft":"Server links: text only, not verified");
        if(links.omitted)lines.emplace_back(std::to_string(links.omitted)+(de?" unsichere Links ausgelassen":" unsafe links omitted"));
        if(links.entries.empty())lines.emplace_back(de?"Keine Links empfangen":"No links received");
        for(const auto& row:links.entries){
            if(!display_server_https779(row.url))continue; // defense-in-depth; never display credential URLs
            lines.emplace_back();append(label(row,de));append(row.url);
        }
    }
    std::string console(size_t& offset)const{
        offset=std::min(offset,lines.size()>page?lines.size()-page:0);
        std::string text=german?"SERVERLINKS\n\n\n":"SERVER LINKS\n\n\n";
        for(size_t n=offset;n<std::min(lines.size(),offset+page);++n)text+=lines[n]+'\n';
        return text;
    }
};
}
