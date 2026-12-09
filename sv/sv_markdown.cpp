#include "sv_markdown.h"
#include "sv_markdown_parser.h"
#include "md4c.h"
#include "imgui_rich_md/third_party/stb_image.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <fstream>
#include <limits>
#include <sstream>
#include <cstdio>
#include <exception>
#include "imgui_internal.h"

namespace SvImGui {
namespace {
bool Utf8(const std::string& s) {
    for (size_t i=0;i<s.size();) {
        unsigned char c=(unsigned char)s[i++];
        if (c<0x80) { if (!c) return false; continue; }
        unsigned n=0; uint32_t cp=0, minimum=0;
        if(c>=0xc2&&c<=0xdf){n=1;cp=c&31;minimum=0x80;}
        else if(c>=0xe0&&c<=0xef){n=2;cp=c&15;minimum=0x800;}
        else if(c>=0xf0&&c<=0xf4){n=3;cp=c&7;minimum=0x10000;}
        else return false;
        if(i+n>s.size()) return false;
        while(n--){unsigned char b=(unsigned char)s[i++];if((b&0xc0)!=0x80)return false;cp=(cp<<6)|(b&63);}
        if(cp<minimum||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return false;
    } return true;
}
bool Boundary(const std::string& s,size_t p) {
    return p<=s.size()&&(p==s.size()||((unsigned char)s[p]&0xc0)!=0x80);
}
int Hex(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
bool Decode(const std::string& s,std::string& out) {
    out.clear();for(size_t i=0;i<s.size();++i){if(s[i]=='%'){if(i+2>=s.size()||Hex(s[i+1])<0||Hex(s[i+2])<0)return false;out+=(char)(Hex(s[i+1])*16+Hex(s[i+2]));i+=2;}else out+=s[i];}
    return Utf8(out);
}
size_t LineStart(const std::string& s,size_t p) {while(p&&s[p-1]!='\n')--p;return p;}
size_t LineEnd(const std::string& s,size_t p) {auto e=s.find('\n',p);return e==std::string::npos?s.size():e+1;}
size_t Nonblank(const std::string& s,size_t p){while(p<s.size()&&(s[p]==' '||s[p]=='\t'||s[p]=='\r'||s[p]=='\n'))++p;return p;}
struct Parser {
    MarkdownDocument& d;
    std::vector<MarkdownBlock> blocks;
    std::vector<MarkdownTask> tasks;
    int depth=0;
    size_t cursor=0;
    bool needsStart=false;
    std::vector<MarkdownBlock*> nodes;
    unsigned colorDepth=0;
    std::vector<bool> nodeHasText;
    static int Enter(MD_BLOCKTYPE t,void* detail,void* u) {
        auto& p=*(Parser*)u;
        if(t==MD_BLOCK_DOC)return 0;
        if(p.depth++==0) {
            MarkdownBlock b; b.begin=LineStart(p.d.source,Nonblank(p.d.source,p.cursor));
            switch(t){case MD_BLOCK_H:b.kind=MarkdownBlockKind::Heading;break;
            case MD_BLOCK_UL:case MD_BLOCK_OL:b.kind=MarkdownBlockKind::List;break;
            case MD_BLOCK_QUOTE:b.kind=MarkdownBlockKind::Quote;break;
            case MD_BLOCK_TABLE:b.kind=MarkdownBlockKind::Table;break;
            case MD_BLOCK_CODE:b.kind=MarkdownBlockKind::Code;break;
            case MD_BLOCK_HR:b.kind=MarkdownBlockKind::Divider;break;default:break;}
            p.blocks.push_back(b);p.needsStart=true;
        } else {
            MarkdownBlock child;child.begin=LineStart(p.d.source,Nonblank(p.d.source,p.cursor));
            child.kind=(t==MD_BLOCK_UL||t==MD_BLOCK_OL||t==MD_BLOCK_LI)?MarkdownBlockKind::List:
                t==MD_BLOCK_QUOTE?MarkdownBlockKind::Quote:
                (t==MD_BLOCK_TABLE||t==MD_BLOCK_THEAD||t==MD_BLOCK_TBODY||t==MD_BLOCK_TR||t==MD_BLOCK_TH||t==MD_BLOCK_TD)?MarkdownBlockKind::Table:
                t==MD_BLOCK_CODE?MarkdownBlockKind::Code:MarkdownBlockKind::Paragraph;
            p.nodes.back()->children.push_back(child);
        }
        p.nodes.push_back(p.depth==1?&p.blocks.back():&p.nodes.back()->children.back());
        auto& node=*p.nodes.back();
        node.role=t==MD_BLOCK_LI?MarkdownBlockRole::ListItem:t==MD_BLOCK_THEAD?MarkdownBlockRole::TableHead:
            t==MD_BLOCK_TBODY?MarkdownBlockRole::TableBody:t==MD_BLOCK_TR?MarkdownBlockRole::TableRow:
            (t==MD_BLOCK_TH||t==MD_BLOCK_TD)?MarkdownBlockRole::TableCell:MarkdownBlockRole::Block;
        if(t==MD_BLOCK_H){node.kind=MarkdownBlockKind::Heading;node.headingLevel=((MD_BLOCK_H_DETAIL*)detail)->level;}
        p.nodeHasText.push_back(false);
        if(t==MD_BLOCK_LI&&((MD_BLOCK_LI_DETAIL*)detail)->is_task) {
            auto* a=(MD_BLOCK_LI_DETAIL*)detail;MarkdownTask task;
            task.marker=a->task_mark_offset;task.checked=a->task_mark=='x'||a->task_mark=='X';
            task.checkedSpelling=a->task_mark=='X'?'X':'x';
            task.version=p.d.version;p.tasks.push_back(task);
        }return 0;
    }
    static int Leave(MD_BLOCKTYPE t,void*,void* u) {
        auto& p=*(Parser*)u;if(t==MD_BLOCK_DOC)return 0;
        if(t==MD_BLOCK_LI&&!p.nodeHasText.back())
            p.cursor=LineEnd(p.d.source,p.nodes.back()->begin);
        p.nodes.back()->end=p.cursor;p.nodes.pop_back();p.nodeHasText.pop_back();
        if(--p.depth==0) {
            auto& b=p.blocks.back();
            if(p.needsStart&&p.cursor<=b.begin)p.cursor=LineEnd(p.d.source,b.begin);
            if(b.kind==MarkdownBlockKind::Code) {
                size_t first=Nonblank(p.d.source,b.begin),n=0;
                char mark=first<p.d.source.size()?p.d.source[first]:0;
                while(first+n<p.d.source.size()&&p.d.source[first+n]==mark)++n;
                if((mark=='`'||mark=='~')&&n>=3) {
                    size_t line=LineEnd(p.d.source,b.begin);
                    while(line<p.d.source.size()) {
                        size_t a=line;while(a<p.d.source.size()&&p.d.source[a]==' ')++a;
                        size_t end=a;while(end<p.d.source.size()&&p.d.source[end]==mark)++end;
                        if(end-a>=n&&Nonblank(p.d.source,end)>=LineEnd(p.d.source,line)) {
                            p.cursor=LineEnd(p.d.source,line);break;
                        }
                        line=LineEnd(p.d.source,line);
                    }
                    if(line>=p.d.source.size())p.cursor=p.d.source.size();
                }
            }
            if(b.kind==MarkdownBlockKind::Quote) {
                while(p.cursor<p.d.source.size()) {
                    size_t end=LineEnd(p.d.source,p.cursor),pos=p.cursor;
                    while(pos<end&&(p.d.source[pos]==' '||p.d.source[pos]=='\t'))++pos;
                    if(pos>=end||p.d.source[pos]!='>')break;
                    ++pos;while(pos<end&&std::isspace((unsigned char)p.d.source[pos]))++pos;
                    if(pos!=end)break;p.cursor=end;
                }
            }
            if(b.kind==MarkdownBlockKind::Heading&&p.cursor<p.d.source.size()) {
                size_t at=Nonblank(p.d.source,p.cursor),end=LineEnd(p.d.source,p.cursor);
                if(at<end&&(p.d.source[at]=='='||p.d.source[at]=='-')) {
                    char mark=p.d.source[at];while(at<end&&p.d.source[at]==mark)++at;
                    if(Nonblank(p.d.source,at)>=end)p.cursor=end;
                }
            }
            b.end=p.cursor;p.needsStart=false;
        }return 0;
    }
    static int Text(MD_TEXTTYPE type,const MD_CHAR* text,MD_SIZE n,void* u) {
        auto& p=*(Parser*)u;size_t at=(size_t)(text-p.d.source.data());
        if(at>p.d.source.size()||n>p.d.source.size()-at)return 0;
        if(type==MD_TEXT_HTML) {
            const std::string tag(text,n),prefix="<span data-md-color='#";
            if(tag=="</span>") {if(!p.colorDepth)return 1;--p.colorDepth;}
            else {
                if(tag.size()!=prefix.size()+8||tag.compare(0,prefix.size(),prefix)!=0||tag.substr(tag.size()-2)!="'>")return 1;
                for(size_t i=prefix.size();i<prefix.size()+6;++i)if(Hex(tag[i])<0)return 1;
                ++p.colorDepth;
            }
        }
        if(!p.blocks.empty()&&p.needsStart) {
            auto& b=p.blocks.back();size_t start=LineStart(p.d.source,at);
            // A code block's delimiter is not part of MD_TEXT_CODE. Its start
            // remains the first unconsumed source line captured on block entry.
            (void)b;(void)start;
            p.needsStart=false;
        }
        if(type!=MD_TEXT_SOFTBR&&type!=MD_TEXT_BR) {
            for(size_t i=0;i<p.nodes.size();++i) {
                if(!p.nodeHasText[i]&&i>0&&p.nodes[i]->kind!=MarkdownBlockKind::Code)
                    p.nodes[i]->begin=LineStart(p.d.source,at);
                p.nodeHasText[i]=true;
            }
        }
        p.cursor=std::max(p.cursor,LineEnd(p.d.source,n?at+n-1:at));return 0;
    }
};
bool Parse(MarkdownDocument& d,const std::vector<MarkdownBlock>& old,
           size_t changeBegin=0,size_t changeEnd=0,ptrdiff_t delta=0) {
    Parser p{d};MD_PARSER parser{};parser.flags=MarkdownParserFlags;
    parser.enter_block=Parser::Enter;parser.leave_block=Parser::Leave;parser.text=Parser::Text;
    parser.enter_span=[](MD_SPANTYPE,void*,void*){return 0;};parser.leave_span=parser.enter_span;
    if(d.source.size()>UINT_MAX||md_parse(d.source.data(),(MD_SIZE)d.source.size(),&parser,&p)||p.colorDepth)return false;
    std::vector<MarkdownId> used;
    for(size_t i=0;i<p.blocks.size();++i) {
        auto& b=p.blocks[i]; if(i==0)b.begin=0;
        b.end=i+1<p.blocks.size()?p.blocks[i+1].begin:d.source.size();
        for(const auto& ob:old) {
            if(changeBegin<=ob.begin&&changeEnd>=ob.end&&delta==-(ptrdiff_t)(changeEnd-changeBegin))continue;
            size_t mapped=ob.begin>=changeEnd?(size_t)((ptrdiff_t)ob.begin+delta):ob.begin>=changeBegin?changeBegin:ob.begin;
            if(mapped>=b.begin&&mapped<b.end&&std::find(used.begin(),used.end(),ob.id)==used.end()){b.id=ob.id;used.push_back(b.id);break;}
        }
        if(!b.id)b.id=d.allocateId();
    }
    std::function<void(std::vector<MarkdownBlock>&,const std::vector<MarkdownBlock>&)> identify;
    identify=[&](std::vector<MarkdownBlock>& children,const std::vector<MarkdownBlock>& previous) {
        std::vector<MarkdownId> assigned;
        for(auto& child:children) {
            const MarkdownBlock* match=nullptr;
            for(auto& candidate:previous) {
                if(changeBegin<=candidate.begin&&changeEnd>=candidate.end&&delta==-(ptrdiff_t)(changeEnd-changeBegin))continue;
                size_t mapped=candidate.begin>=changeEnd?(size_t)((ptrdiff_t)candidate.begin+delta):candidate.begin>=changeBegin?changeBegin:candidate.begin;
                if(mapped==child.begin&&candidate.kind==child.kind&&std::find(assigned.begin(),assigned.end(),candidate.id)==assigned.end()){match=&candidate;break;}
            }
            child.id=match?match->id:d.allocateId();assigned.push_back(child.id);
            identify(child.children,match?match->children:std::vector<MarkdownBlock>{});
        }
    };
    for(auto& b:p.blocks) {
        auto ob=std::find_if(old.begin(),old.end(),[&](const MarkdownBlock& x){return x.id==b.id;});
        identify(b.children,ob==old.end()?std::vector<MarkdownBlock>{}:ob->children);
    }
    for(auto& t:p.tasks) {
        std::function<void(const std::vector<MarkdownBlock>&)> owner;
        owner=[&](const std::vector<MarkdownBlock>& nodes){for(auto& node:nodes)if(t.marker>=node.begin&&t.marker<node.end){if(!t.block||node.role==MarkdownBlockRole::ListItem)t.block=node.id;owner(node.children);}};
        owner(p.blocks);
        for(const auto& previous:d.tasks) {
            if(previous.block!=t.block)continue;
            size_t mapped=previous.marker;
            if(mapped>=changeEnd)mapped=(size_t)((ptrdiff_t)mapped+delta);
            else if(mapped>=changeBegin&&!(changeEnd==changeBegin+1&&delta==0))continue;
            if(mapped==t.marker){t.id=previous.id;if(!t.checked)t.checkedSpelling=previous.checkedSpelling;break;}
        }
        if(!t.id)t.id=d.allocateId();
    }
    d.blocks=std::move(p.blocks);d.tasks=std::move(p.tasks);return true;
}
MarkdownSnapshot Snapshot(const MarkdownDocument& d){return {d.source,d.blocks,d.tasks};}
bool Commit(MarkdownDocument& d,const MarkdownPolicy& policy,uint64_t version,size_t a,size_t b,
            const std::string& replacement,const char* description,bool task,MarkdownId span=0) {
    if(!MarkdownCanEdit(d,policy,task)||version!=d.version||d.version==std::numeric_limits<uint64_t>::max()||a>b||!Boundary(d.source,a)||!Boundary(d.source,b)||!Utf8(replacement))return false;
    if(d.source.compare(a,b-a,replacement)==0)return false;
    MarkdownTransaction tr;tr.fromVersion=d.version;tr.before=Snapshot(d);tr.description=description;tr.taskOnly=task;
    for(auto& block:d.blocks)if(block.end>a&&block.begin<=b)tr.targets.push_back(block.id);
    if(span)tr.targets.push_back(span);
    d.source.replace(a,b-a,replacement);++d.version;
    if(!Parse(d,tr.before.blocks,a,b,(ptrdiff_t)replacement.size()-(ptrdiff_t)(b-a))){d.source=tr.before.source;d.blocks=tr.before.blocks;--d.version;return false;}
    tr.toVersion=d.version;tr.after=Snapshot(d);d.undo.push_back(std::move(tr));d.redo.clear();return true;
}
bool FindPath(const std::vector<MarkdownBlock>& blocks,MarkdownId id,std::vector<size_t>& path) {
    for(size_t i=0;i<blocks.size();++i){path.push_back(i);if(blocks[i].id==id||FindPath(blocks[i].children,id,path))return true;path.pop_back();}return false;
}
const MarkdownBlock* Find(const MarkdownDocument& d,MarkdownId id) {
    std::vector<size_t> path;if(!FindPath(d.blocks,id,path))return nullptr;
    auto* nodes=&d.blocks;const MarkdownBlock* found=nullptr;
    for(size_t i:path){found=&(*nodes)[i];nodes=&found->children;}return found;
}
std::vector<MarkdownBlock>* Siblings(std::vector<MarkdownBlock>& blocks,const std::vector<size_t>& path) {
    auto* nodes=&blocks;for(size_t i=0;i+1<path.size();++i){if(path[i]>=nodes->size())return nullptr;nodes=&(*nodes)[path[i]].children;}return nodes;
}
bool SameShape(const std::vector<MarkdownBlock>& a,const std::vector<MarkdownBlock>& b) {
    if(a.size()!=b.size())return false;
    for(size_t i=0;i<a.size();++i)if(a[i].kind!=b[i].kind||a[i].role!=b[i].role||!SameShape(a[i].children,b[i].children))return false;return true;
}
void CopyTreeIds(std::vector<MarkdownBlock>& fresh,const std::vector<MarkdownBlock>& prior) {
    for(size_t i=0;i<fresh.size();++i){fresh[i].id=prior[i].id;CopyTreeIds(fresh[i].children,prior[i].children);}
}
void RestoreTaskIdentity(MarkdownDocument& d,const MarkdownSnapshot& prior) {
    MarkdownDocument oldDocument;oldDocument.blocks=prior.blocks;
    for(auto& task:d.tasks) {
        std::function<void(const std::vector<MarkdownBlock>&)> owner;
        task.block=0;owner=[&](const std::vector<MarkdownBlock>& nodes){for(auto& node:nodes)if(task.marker>=node.begin&&task.marker<node.end){if(!task.block||node.role==MarkdownBlockRole::ListItem)task.block=node.id;owner(node.children);}};owner(d.blocks);
        auto* node=Find(d,task.block);auto* previousNode=Find(oldDocument,task.block);if(!node||!previousNode)continue;
        // md4c gives at most one task marker for each LI; the stable item ID
        // remains identity even when a numbered-list prefix changes byte length.
        for(auto& old:prior.tasks)if(old.block==task.block){task.id=old.id;if(!task.checked)task.checkedSpelling=old.checkedSpelling;break;}
    }
}
bool History(MarkdownDocument& d,const MarkdownPolicy& p,bool redo) {
    auto& from=redo?d.redo:d.undo;auto& to=redo?d.undo:d.redo;
    if(from.empty()||d.version==std::numeric_limits<uint64_t>::max()||!MarkdownCanEdit(d,p,p.mode!=MarkdownMode::Editor))return false;
    // Reduced modes must not undo an earlier arbitrary editor mutation.
    if(p.mode!=MarkdownMode::Editor&&!from.back().taskOnly)return false;
    auto tr=from.back();from.pop_back();auto snap=redo?tr.after:tr.before;
    d.source=snap.source;++d.version;d.blocks=snap.blocks;d.tasks=snap.tasks;
    for(auto& task:d.tasks)task.version=d.version;
    to.push_back(std::move(tr));return true;
}
}
bool InitializeMarkdown(MarkdownDocument& d,MarkdownId id,const std::string& s,std::function<MarkdownId()> alloc) {
    if(!id||!alloc||!Utf8(s)||(d.id==id&&d.version==std::numeric_limits<uint64_t>::max()))return false;MarkdownDocument fresh;
    fresh.id=id;fresh.source=s;fresh.allocateId=std::move(alloc);fresh.sentinelId=fresh.allocateId();fresh.version=d.id==id?d.version+1:1;
    if(d.id==id)fresh.editable=d.editable;
    if(!Parse(fresh,{}))return false;d=std::move(fresh);return true;
}
bool MarkdownCanEdit(const MarkdownDocument& d,const MarkdownPolicy& p,bool task) {
    return d.editable&&!p.immutable&&(p.mode==MarkdownMode::Editor||
        (task&&(p.mode==MarkdownMode::ReducedEdit||p.renderOnlyTaskToggle)));
}
bool ReplaceMarkdown(MarkdownDocument& d,const MarkdownPolicy& p,uint64_t v,size_t a,size_t b,const std::string& s,const char* why){return Commit(d,p,v,a,b,s,why,false);}
bool ToggleMarkdownTask(MarkdownDocument& d,const MarkdownPolicy& p,const MarkdownTask& task) {
    if(task.version!=d.version)return false;
    auto it=std::find_if(d.tasks.begin(),d.tasks.end(),[&](const MarkdownTask& t){return t.id==task.id&&t.marker==task.marker&&t.block==task.block;});
    if(it==d.tasks.end()||task.marker==0||task.marker+1>=d.source.size()||d.source[task.marker-1]!='['||d.source[task.marker+1]!=']')return false;
    return Commit(d,p,task.version,task.marker,task.marker+1,it->checked?" ":std::string(1,it->checkedSpelling),"Toggle task",true,task.id);
}
bool UndoMarkdown(MarkdownDocument& d,const MarkdownPolicy& p){return History(d,p,false);}
bool RedoMarkdown(MarkdownDocument& d,const MarkdownPolicy& p){return History(d,p,true);}
bool InsertMarkdown(MarkdownDocument& d,const MarkdownPolicy& p,MarkdownId before,const std::string& s) {
    size_t at=d.source.size();if(before&&before!=d.sentinelId){auto* b=Find(d,before);if(!b)return false;at=b->begin;}
    std::string text=s;if(text.empty())return false;
    if(at&&d.source[at-1]!='\n')text="\n\n"+text;
    if(text.back()!='\n')text+="\n";text+="\n";
    return ReplaceMarkdown(d,p,d.version,at,at,text,"Insert blocks");
}
bool RemoveMarkdownBlock(MarkdownDocument& d,const MarkdownPolicy& p,MarkdownId id){auto* b=Find(d,id);return b&&ReplaceMarkdown(d,p,d.version,b->begin,b->end,"","Remove block");}
bool MoveMarkdownBlock(MarkdownDocument& d,const MarkdownPolicy& p,MarkdownId id,MarkdownId before) {
    auto* b=Find(d,id);auto* target=Find(d,before);if(!b||id==before||(!target&&before&&before!=d.sentinelId))return false;
    if(!MarkdownCanEdit(d,p))return false;
    std::vector<size_t> path,targetPath;FindPath(d.blocks,id,path);
    if(target){FindPath(d.blocks,before,targetPath);if(path.size()!=targetPath.size()||!std::equal(path.begin(),path.end()-1,targetPath.begin()))return false;}
    auto expected=d.blocks;auto* siblings=Siblings(expected,path);
    size_t at=target?target->begin:(path.size()==1?d.source.size():siblings->back().end),a=b->begin,e=b->end;
    if(a>=e||at>a&&at<e)return false;
    if(at==a||at==e)return false;
    std::string text=d.source.substr(a,e-a),result=d.source;result.erase(a,e-a);if(at>e)at-=e-a;
    const std::string newline=d.source.find("\r\n")!=std::string::npos?"\r\n":"\n";
    auto separated=[](const std::string& s,size_t end) {
        if(!end)return true;size_t p=end;
        if(s[p-1]!='\n')return false;--p;if(p&&s[p-1]=='\r')--p;
        return p&&s[p-1]=='\n';
    };
    if(path.size()>1) {
        if(at&&result[at-1]!='\n')text=newline+text;
        if(at<result.size()&&text.back()!='\n')text+=newline;
    } else {
        if(at&&!separated(result,at)){if(result[at-1]!='\n')text=newline+text;text=newline+text;}
        if(at<result.size()&&!separated(text,text.size())){if(text.back()!='\n')text+=newline;text+=newline;}
    }
    result.insert(at,text);
    auto moving=(*siblings)[path.back()];siblings->erase(siblings->begin()+(ptrdiff_t)path.back());
    auto dest=std::find_if(siblings->begin(),siblings->end(),[&](const MarkdownBlock& x){return x.id==before;});siblings->insert(dest,moving);
    MarkdownDocument probe;probe.source=result;probe.version=d.version;probe.allocateId=d.allocateId;
    if(!Parse(probe,{})||!SameShape(probe.blocks,expected))return false;
    auto prior=Snapshot(d);
    if(!ReplaceMarkdown(d,p,d.version,0,d.source.size(),result,"Move block"))return false;
    CopyTreeIds(d.blocks,expected);RestoreTaskIdentity(d,prior);d.undo.back().after=Snapshot(d);
    return true;
}
bool SplitMarkdownBlock(MarkdownDocument& d,const MarkdownPolicy& p,MarkdownId id,size_t at) {
    auto* block=Find(d,id);
    if(!block||!MarkdownCanEdit(d,p)||at<=block->begin||at>=block->end||!Boundary(d.source,at))return false;
    const auto b=*block;std::vector<size_t> path;FindPath(d.blocks,id,path);
    std::string newline=d.source.find("\r\n")!=std::string::npos?"\r\n":"\n";
    std::string left=d.source.substr(b.begin,at-b.begin),right=d.source.substr(at,b.end-at),replacement;
    auto trim=[](std::string text){while(!text.empty()&&std::isspace((unsigned char)text.back()))text.pop_back();return text;};
    auto blank=[](std::string prefix){while(!prefix.empty()&&std::isspace((unsigned char)prefix.back()))prefix.pop_back();return prefix;};
    auto childBoundary=[&](MarkdownBlockRole role) {
        for(size_t i=1;i<b.children.size();++i)if(b.children[i].begin==at&&(role==MarkdownBlockRole::Block||b.children[i].role==role))return true;
        return false;
    };
    if(b.kind==MarkdownBlockKind::Paragraph) {
        if(path.size()>1)return false; // An arbitrary partial nested paragraph is not a structural boundary.
        replacement=left+newline+newline+right;
    } else if(b.kind==MarkdownBlockKind::Heading) {
        size_t start=LineStart(d.source,Nonblank(d.source,b.begin)),firstEnd=LineEnd(d.source,start);
        size_t hash=d.source.find('#',start),content=start;std::string prefix;
        if(hash<firstEnd) {
            content=hash;while(content<firstEnd&&d.source[content]=='#')++content;
            if(content<firstEnd&&(d.source[content]==' '||d.source[content]=='\t'))++content;
            prefix=d.source.substr(start,content-start);
        } else {
            prefix=std::string(b.headingLevel?b.headingLevel:1,'#')+" ";
            firstEnd=LineEnd(d.source,start);
        }
        size_t textEnd=firstEnd;while(textEnd>content&&(d.source[textEnd-1]=='\r'||d.source[textEnd-1]=='\n'))--textEnd;
        if(at<=content||at>=textEnd)return false;
        std::string outer=hash<firstEnd?d.source.substr(start,hash-start):"";
        replacement=prefix+d.source.substr(content,at-content)+newline+blank(outer)+newline+
            prefix+d.source.substr(at,textEnd-at)+newline+newline;
    } else if(b.kind==MarkdownBlockKind::Code) {
        size_t start=LineStart(d.source,Nonblank(d.source,b.begin)),openingEnd=LineEnd(d.source,start);
        size_t mark=d.source.find_first_of("`~",start);
        if(mark>=openingEnd||LineStart(d.source,at)!=at||at<=openingEnd)return false;
        char c=d.source[mark];size_t count=0;while(mark+count<openingEnd&&d.source[mark+count]==c)++count;
        if(count<3)return false;
        std::string prefix=d.source.substr(start,mark-start),fence(count,c);
        size_t closing=d.source.size(),closingEnd=closing;
        for(size_t line=openingEnd;line<d.source.size();line=LineEnd(d.source,line)) {
            size_t end=LineEnd(d.source,line),pos=line;
            if(d.source.compare(pos,prefix.size(),prefix)!=0)continue;pos+=prefix.size();
            size_t n=0;while(pos+n<end&&d.source[pos+n]==c)++n;
            if(n<count)continue;size_t rest=pos+n;while(rest<end&&std::isspace((unsigned char)d.source[rest]))++rest;
            if(rest==end){closing=line;closingEnd=end;break;}
        }
        if(at>=closing||at>=b.end)return false;
        std::string opening=d.source.substr(start,openingEnd-start);
        if(opening.empty()||opening.back()!='\n')opening+=newline;
        replacement=opening+d.source.substr(openingEnd,at-openingEnd);
        if(replacement.back()!='\n')replacement+=newline;
        replacement+=prefix+fence+newline+blank(prefix)+newline+opening;
        replacement+=d.source.substr(at,closing-at);
        if(replacement.back()!='\n')replacement+=newline;
        replacement+=prefix+fence+newline;
        if(closingEnd<b.end)replacement+=d.source.substr(closingEnd,b.end-closingEnd);
    } else if(b.kind==MarkdownBlockKind::Quote) {
        if(LineStart(d.source,at)!=at||!childBoundary(MarkdownBlockRole::Block))return false;
        size_t first=LineStart(d.source,Nonblank(d.source,b.begin));
        auto marker=d.source.find('>',first);if(marker>=LineEnd(d.source,first))return false;
        std::string outer=d.source.substr(first,marker-first);
        replacement=trim(left)+newline+blank(outer)+newline+right;
    } else if(b.kind==MarkdownBlockKind::List) {
        if(LineStart(d.source,at)!=at)return false;
        if(b.role==MarkdownBlockRole::ListItem) {
            if(!childBoundary(MarkdownBlockRole::Block))return false;
            size_t first=LineStart(d.source,Nonblank(d.source,b.begin)),pos=first;
            while(pos<d.source.size()&&std::isspace((unsigned char)d.source[pos])&&d.source[pos]!='\n')++pos;
            size_t markEnd=pos;while(markEnd<d.source.size()&&std::isdigit((unsigned char)d.source[markEnd]))++markEnd;
            if(markEnd==pos)++markEnd;else ++markEnd;
            if(markEnd>=d.source.size())return false;
            if(d.source[markEnd]==' '||d.source[markEnd]=='\t')++markEnd;
            size_t strip=0;while(strip<right.size()&&(right[strip]==' '||right[strip]=='\t'))++strip;
            replacement=trim(left)+newline+newline+d.source.substr(first,markEnd-first)+right.substr(strip);
        } else {
            if(!childBoundary(MarkdownBlockRole::ListItem))return false;
            // Different valid GFM list markers keep the two resulting containers
            // distinct without adding non-GFM separators or hidden HTML.
            std::vector<size_t> changes;
            for(auto& item:b.children)if(item.role==MarkdownBlockRole::ListItem&&item.begin>=at)changes.push_back(item.begin-at);
            for(size_t offset:changes) {
                size_t pos=offset;while(pos<right.size()&&(right[pos]==' '||right[pos]=='\t'))++pos;
                while(pos<right.size()&&std::isdigit((unsigned char)right[pos]))++pos;
                if(pos>=right.size())return false;
                char& marker=right[pos];
                if(marker=='-'||marker=='*'||marker=='+')marker=marker=='-'?'*':'-';
                else if(marker=='.'||marker==')')marker=marker=='.'?')':'.';else return false;
            }
            replacement=trim(left)+newline+newline+right;
        }
    } else if(b.kind==MarkdownBlockKind::Table) {
        if(b.role!=MarkdownBlockRole::Block||LineStart(d.source,at)!=at)return false;
        size_t headerEnd=LineEnd(d.source,LineEnd(d.source,b.begin));
        bool row=false;for(auto& body:b.children)if(body.role==MarkdownBlockRole::TableBody)
            for(size_t i=1;i<body.children.size();++i)if(body.children[i].role==MarkdownBlockRole::TableRow&&body.children[i].begin==at)row=true;
        if(!row||at<=headerEnd)return false;
        replacement=trim(left)+newline+newline+d.source.substr(b.begin,headerEnd-b.begin)+right;
    } else return false; // A divider is atomic.
    std::string candidate=d.source;candidate.replace(b.begin,b.end-b.begin,replacement);
    MarkdownDocument probe;probe.source=candidate;probe.allocateId=d.allocateId;
    if(!Parse(probe,{}))return false;
    auto* oldSiblings=Siblings(d.blocks,path);auto* newSiblings=Siblings(probe.blocks,path);
    if(!newSiblings||newSiblings->size()!=oldSiblings->size()+1||path.back()+1>=newSiblings->size()||
        (*newSiblings)[path.back()].kind!=b.kind||(*newSiblings)[path.back()+1].kind!=b.kind)return false;
    std::vector<MarkdownBlock> firstChildren,secondChildren;
    if(b.kind==MarkdownBlockKind::List||b.kind==MarkdownBlockKind::Quote) {
        for(auto& child:b.children) {
            if(child.end<=at)firstChildren.push_back(child);
            else if(child.begin>=at)secondChildren.push_back(child);
            else return false;
        }
        if(!SameShape((*newSiblings)[path.back()].children,firstChildren)||
           !SameShape((*newSiblings)[path.back()+1].children,secondChildren))return false;
    }
    auto prior=Snapshot(d);
    if(!ReplaceMarkdown(d,p,d.version,b.begin,b.end,replacement,"Split block"))return false;
    auto* updated=Siblings(d.blocks,path);(*updated)[path.back()].id=id;
    if(b.kind==MarkdownBlockKind::List||b.kind==MarkdownBlockKind::Quote) {
        CopyTreeIds((*updated)[path.back()].children,firstChildren);CopyTreeIds((*updated)[path.back()+1].children,secondChildren);
    }
    RestoreTaskIdentity(d,prior);
    d.undo.back().targets.push_back(id);d.undo.back().after=Snapshot(d);return true;
}
bool MergeMarkdownBlock(MarkdownDocument& d,const MarkdownPolicy& p,MarkdownId first) {
    std::vector<size_t> path;if(!FindPath(d.blocks,first,path)||!MarkdownCanEdit(d,p))return false;
    auto* siblings=Siblings(d.blocks,path);size_t index=path.back();if(index+1>=siblings->size())return false;
    const auto a=(*siblings)[index],b=(*siblings)[index+1];
    if(a.kind!=b.kind||a.role!=b.role||a.kind==MarkdownBlockKind::Divider)return false;
    std::string left=d.source.substr(a.begin,a.end-a.begin),right=d.source.substr(b.begin,b.end-b.begin),replacement;
    auto trim=[](std::string s){while(!s.empty()&&std::isspace((unsigned char)s.back()))s.pop_back();return s;};
    const std::string nl=d.source.find("\r\n")!=std::string::npos?"\r\n":"\n";
    if(a.kind==MarkdownBlockKind::Paragraph) {
        if(path.size()>1)return false;size_t pos=0;while(pos<right.size()&&std::isspace((unsigned char)right[pos]))++pos;
        replacement=trim(left)+" "+right.substr(pos);
    } else if(a.kind==MarkdownBlockKind::Heading) {
        auto content=[](std::string text){size_t pos=0;while(pos<text.size()&&(text[pos]==' '||text[pos]=='\t'))++pos;while(pos<text.size()&&text[pos]=='#')++pos;if(pos<text.size()&&text[pos]==' ')++pos;return text.substr(pos,text.find_first_of("\r\n",pos)-pos);};
        if(path.size()>1)return false;
        replacement=std::string(a.headingLevel?a.headingLevel:1,'#')+" "+content(left)+" "+content(right)+nl+nl;
    } else if(a.kind==MarkdownBlockKind::Code) {
        if(path.size()>1)return false;
        auto code=[](const std::string& text,std::string& info,std::string& body) {
            size_t first=Nonblank(text,0),end=LineEnd(text,first),pos=first;char mark=text[pos];size_t n=0;
            while(pos+n<end&&text[pos+n]==mark)++n;if((mark!='`'&&mark!='~')||n<3)return false;
            info=text.substr(pos+n,end-pos-n);while(!info.empty()&&(info.back()=='\n'||info.back()=='\r'))info.pop_back();
            size_t close=text.size();for(size_t line=end;line<text.size();line=LineEnd(text,line)){size_t x=line;while(x<text.size()&&text[x]==' ')++x;size_t k=0;while(x+k<text.size()&&text[x+k]==mark)++k;if(k>=n){close=line;break;}}
            body=text.substr(end,close-end);return true;
        };
        std::string info1,body1,info2,body2;if(!code(left,info1,body1)||!code(right,info2,body2)||info1!=info2)return false;
        std::string body=body1;if(!body.empty()&&body.back()!='\n')body+=nl;body+=body2;
        size_t longest=0,run=0;for(char c:body){if(c=='~')longest=std::max(longest,++run);else run=0;}
        std::string fence(std::max<size_t>(3,longest+1),'~');replacement=fence+info1+nl+body;
        if(!body.empty()&&body.back()!='\n')replacement+=nl;replacement+=fence+nl+nl;
    } else if(a.kind==MarkdownBlockKind::Quote) {
        if(path.size()>1)return false;replacement=trim(left)+nl+">"+nl+right;
    } else if(a.kind==MarkdownBlockKind::List) {
        if(a.role==MarkdownBlockRole::ListItem) {
            size_t pos=0;while(pos<right.size()&&(right[pos]==' '||right[pos]=='\t'))++pos;
            size_t marker=pos;while(pos<right.size()&&std::isdigit((unsigned char)right[pos]))++pos;
            if(pos==marker)++pos;else ++pos;
            if(pos<right.size()&&(right[pos]==' '||right[pos]=='\t'))++pos;
            replacement=trim(left)+nl+nl+std::string(pos,' ')+right.substr(pos);
        } else {
            if(path.size()>1)return false;
            size_t start=Nonblank(left,0),end=start;while(end<left.size()&&std::isdigit((unsigned char)left[end]))++end;
            if(end==start)++end;else ++end;std::string marker=left.substr(start,end-start);
            for(auto it=b.children.rbegin();it!=b.children.rend();++it)if(it->role==MarkdownBlockRole::ListItem) {
                if(it->begin<b.begin||it->begin>=b.end)return false;
                size_t pos=it->begin-b.begin;while(pos<right.size()&&(right[pos]==' '||right[pos]=='\t'))++pos;
                size_t stop=pos;while(stop<right.size()&&std::isdigit((unsigned char)right[stop]))++stop;
                if(stop==pos)++stop;else ++stop;if(stop>right.size())return false;right.replace(pos,stop-pos,marker);
            }
            replacement=trim(left)+nl+right;
        }
    } else if(a.kind==MarkdownBlockKind::Table) {
        if(a.role!=MarkdownBlockRole::Block||path.size()>1)return false;
        size_t header1=LineEnd(left,LineEnd(left,0)),header2=LineEnd(right,LineEnd(right,0));
        if(left.substr(0,header1)!=right.substr(0,header2))return false;
        replacement=trim(left)+nl+right.substr(header2);
    } else return false;
    std::string candidate=d.source;candidate.replace(a.begin,b.end-a.begin,replacement);
    MarkdownDocument probe;probe.source=candidate;probe.allocateId=d.allocateId;if(!Parse(probe,{}))return false;
    auto* check=Siblings(probe.blocks,path);
    if(!check||check->size()+1!=siblings->size()||index>=check->size()||(*check)[index].kind!=a.kind)return false;
    auto mergedChildren=a.children;
    if(a.kind==MarkdownBlockKind::List||a.kind==MarkdownBlockKind::Quote) {
        mergedChildren.insert(mergedChildren.end(),b.children.begin(),b.children.end());
        if(!SameShape((*check)[index].children,mergedChildren))return false;
    } else if(a.kind==MarkdownBlockKind::Table) {
        for(auto& body:mergedChildren)if(body.role==MarkdownBlockRole::TableBody)
            for(auto& other:b.children)if(other.role==MarkdownBlockRole::TableBody)body.children.insert(body.children.end(),other.children.begin(),other.children.end());
        if(!SameShape((*check)[index].children,mergedChildren))return false;
    }
    auto prior=Snapshot(d);
    if(!ReplaceMarkdown(d,p,d.version,a.begin,b.end,replacement,"Merge blocks"))return false;
    auto& merged=(*Siblings(d.blocks,path))[index];merged.id=first;
    if(a.kind==MarkdownBlockKind::List||a.kind==MarkdownBlockKind::Quote||a.kind==MarkdownBlockKind::Table)CopyTreeIds(merged.children,mergedChildren);
    RestoreTaskIdentity(d,prior);
    d.undo.back().targets.push_back(first);d.undo.back().after=Snapshot(d);return true;
}
std::vector<MarkdownId> FullySelectedMarkdownBlocks(const MarkdownDocument& d,size_t a,size_t b){
    if(a>b)std::swap(a,b);std::vector<MarkdownId> ids;for(auto& x:d.blocks)if(x.begin>=a&&x.end<=b)ids.push_back(x.id);return ids;
}
bool FormatMarkdown(MarkdownDocument& d,const MarkdownPolicy& p,uint64_t v,size_t a,size_t b,MarkdownFormat f,const std::string& arg){
    if(a>=b||b>d.source.size())return false;std::string s=d.source.substr(a,b-a),pre,post;
    if(f==MarkdownFormat::Bold){pre="**";post="**";}
    if(f==MarkdownFormat::Italic){pre="*";post="*";}
    if(f==MarkdownFormat::Color){
        if(arg.size()!=7||arg[0]!='#')return false;for(size_t i=1;i<7;++i)if(Hex(arg[i])<0)return false;
        pre="<span data-md-color='"+arg+"'>";post="</span>";
        if(s.find('<')!=std::string::npos||s.find('>')!=std::string::npos)return false;
    }
    if(f==MarkdownFormat::Link){
        MarkdownCommand command;if(!IsMarkdownWebUrl(arg)&&!ParseMarkdownCommand(arg,command))return false;
        if(arg.find_first_of("()\r\n<>")!=std::string::npos)return false;pre="[";post="]("+arg+")";
    }
    if(f==MarkdownFormat::Code){
        if(s.find('\n')!=std::string::npos){size_t n=3;while(s.find(std::string(n,'`'))!=std::string::npos)++n;pre=std::string(n,'`')+"\n";post="\n"+std::string(n,'`');}
        else {size_t n=1;while(s.find(std::string(n,'`'))!=std::string::npos)++n;pre=post=std::string(n,'`');if(s.front()=='`'||s.back()=='`'){pre+=" ";post=" "+post;}}
    }
    return ReplaceMarkdown(d,p,v,a,b,pre+s+post,"Format selection");
}
std::string MarkdownComponentSource(MarkdownComponent c) {
    static const char* samples[]={"# Heading","## Heading","### Heading","#### Heading","Text",
        "- Item","1. Item","- [ ] Task","---","| Column | Value |\n| --- | --- |\n| Cell | Cell |",
        "```text\ncode\n```","[Link](https://example.com)","![Alt text](image.png)","[Object](cmd://open?id=actual_id)"};
    return samples[(size_t)c];
}
bool ParseMarkdownCommand(const std::string& s,MarkdownCommand& out) {
    if(s.compare(0,6,"cmd://")!=0)return false;auto q=s.find('?',6);
    if(q==std::string::npos||s.find('#')!=std::string::npos||s.find('&',q)!=std::string::npos||s.compare(q+1,3,"id=")!=0)return false;
    MarkdownCommand c;if(!Decode(s.substr(6,q-6),c.action)||!Decode(s.substr(q+4),c.id)||c.action.empty()||c.id.empty())return false;
    if(c.action.find_first_of("/?&=\\ \t\r\n")!=std::string::npos)return false;
    for(unsigned char x:c.action)if(x<32||x==127)return false;for(unsigned char x:c.id)if(x<32||x==127)return false;
    out=std::move(c);return true;
}
bool IsMarkdownWebUrl(const std::string& s) {
    if(!Utf8(s))return false;std::string lower=s;for(char& c:lower)if(c>='A'&&c<='Z')c+=32;
    size_t n=lower.compare(0,7,"http://")==0?7:lower.compare(0,8,"https://")==0?8:0;
    if(!n||s.size()==n)return false;auto end=s.find_first_of("/?#",n);std::string host=s.substr(n,end-n);
    if(host.empty()||host.find('@')!=std::string::npos)return false;
    for(unsigned char c:s)if(c<=32||c==127||c=='\\'||c=='"'||c=='<'||c=='>')return false;
    return true;
}
bool QueueMarkdownCommand(const std::string& s,const MarkdownActionRegistry& r,std::vector<MarkdownCommand>& q){MarkdownCommand c;if(!ParseMarkdownCommand(s,c))return false;auto it=r.find(c.action);if(it==r.end()||!it->second)return false;q.push_back(std::move(c));return true;}
void DispatchMarkdownCommands(std::vector<MarkdownCommand>& q,const MarkdownActionRegistry& r){auto pending=std::move(q);q.clear();for(auto& c:pending){auto it=r.find(c.action);if(it!=r.end()&&it->second){auto handler=it->second;handler(c.id);}}}
bool ReadMarkdownImage(const std::string& token,const MarkdownImagePolicy& policy,MarkdownImageAsset& out,std::string* error) {
    auto fail=[&](const char* why){if(error)*error=why;out={};return false;};
    std::string path;if(!Decode(token,path)||path.empty())return fail("Invalid UTF-8 path");
    for(char& c:path)if(c=='\\')c='/';
    if(path.compare(0,2,"//")==0||path.find("://")!=std::string::npos||path.find('?')!=std::string::npos||path.find('#')!=std::string::npos)return fail("Only local assets allowed");
    auto colon=path.find(':');if(colon!=std::string::npos&&(colon!=1||!std::isalpha((unsigned char)path[0])||path.size()<3||path[2]!='/')||path.find(':',colon==std::string::npos?path.size():colon+1)!=std::string::npos)return fail("Device/alternate stream forbidden");
    for(unsigned char c:path)if(c<32)return fail("Control character in path");
    std::error_code ec;auto requested=std::filesystem::u8path(path);
    for(auto& root:policy.approvedRoots) {
        auto canonicalRoot=std::filesystem::canonical(root,ec);if(ec){ec.clear();continue;}
        auto file=std::filesystem::canonical(requested.is_absolute()?requested:canonicalRoot/requested,ec);if(ec){ec.clear();continue;}
        auto r=canonicalRoot.begin(),f=file.begin();for(;r!=canonicalRoot.end()&&f!=file.end()&&*r==*f;++r,++f){}
        if(r!=canonicalRoot.end()||f==file.end()||!std::filesystem::is_regular_file(file,ec))continue;
        auto size=std::filesystem::file_size(file,ec);if(ec||!size||size>policy.maxBytes||size>INT_MAX)return fail("Encoded image exceeds budget");
        std::ifstream stream(file,std::ios::binary);if(!stream)return fail("Cannot read image");
        MarkdownImageAsset asset;asset.canonicalPath=file;asset.encoded.resize((size_t)size);
        if(!stream.read((char*)asset.encoded.data(),(std::streamsize)size))return fail("Image read failed");
        int channels=0;if(!stbi_info_from_memory(asset.encoded.data(),(int)asset.encoded.size(),&asset.width,&asset.height,&channels))return fail("Unsupported image");
        if(asset.width<=0||asset.height<=0||(uint32_t)asset.width>policy.maxDimension||(uint32_t)asset.height>policy.maxDimension||
            (uint64_t)asset.width*(uint64_t)asset.height>policy.maxBytes/4)return fail("Decoded image exceeds budget");
        out=std::move(asset);if(error)error->clear();return true;
    }return fail("Asset outside approved roots or missing");
}

namespace {
struct EditorCallbackData { MarkdownWidgetState* state; size_t base; };
int EditorCallback(ImGuiInputTextCallbackData* data) {
    auto& c=*(EditorCallbackData*)data->UserData;
    if(data->EventFlag==ImGuiInputTextFlags_CallbackResize) {
        c.state->editBuffer.resize((size_t)data->BufTextLen);data->Buf=c.state->editBuffer.data();
    } else {
        c.state->selectionBegin=c.base+(size_t)std::min(data->SelectionStart,data->SelectionEnd);
        c.state->selectionEnd=c.base+(size_t)std::max(data->SelectionStart,data->SelectionEnd);
        c.state->caret=c.base+(size_t)data->CursorPos;
    }return 0;
}
void PushStable(MarkdownId id){ImGui::PushID((int)(id>>32));ImGui::PushID((int)id);}
void PopStable(){ImGui::PopID();ImGui::PopID();}
struct StableIdScope {
    explicit StableIdScope(MarkdownId id){PushStable(id);}
    ~StableIdScope(){PopStable();}
};
struct RendererScope {
    RichMd::Context* previousContext;
    RichMd::Context* context;
    RichMd::RawRenderHooks* previousHooks=nullptr;
    bool installed=false;
    explicit RendererScope(RichMd::Context* target):previousContext(RichMd::GetCurrentContext()),context(target){RichMd::SetCurrentContext(target);}
    void Install(RichMd::RawRenderHooks* hooks){previousHooks=RichMd::SetRawRenderHooks(hooks);installed=true;}
    ~RendererScope(){RichMd::SetCurrentContext(context);if(installed)RichMd::SetRawRenderHooks(previousHooks);RichMd::SetCurrentContext(previousContext);}
};
void DecorateEditor(const std::string& text,size_t base,const MarkdownWidgetState& state,ImGuiID id,ImFont* codeFont) {
    auto* parent=ImGui::GetCurrentWindow();ImGuiWindow* child=nullptr;
    for(auto* candidate:parent->DC.ChildWindows)if(candidate->ChildId==id)child=candidate;
    if(!child)return;
    auto* input=ImGui::GetInputTextState(id);
    float scrollX=input?input->Scroll.x:0.f;
    ImVec2 origin(child->Pos.x+ImGui::GetStyle().FramePadding.x-scrollX,
                  child->Pos.y+ImGui::GetStyle().FramePadding.y-child->Scroll.y);
    auto* draw=child->DrawList;draw->PushClipRect(child->InnerClipRect.Min,child->InnerClipRect.Max,true);
    for(auto cached:state.highlightCache) {
        if(cached.end<=base||cached.begin>=base+text.size())continue;
        auto h=cached;h.begin=std::max(h.begin,base)-base;h.end=std::min(h.end,base+text.size())-base;
        size_t pos=h.begin;
        while(pos<h.end) {
            size_t line=LineStart(text,pos),end=std::min(h.end,LineEnd(text,pos));
            while(end>pos&&(text[end-1]=='\n'||text[end-1]=='\r'))--end;
            if(end==pos){pos=LineEnd(text,pos);continue;}
            std::vector<std::pair<size_t,size_t>> ranges;
            size_t a=state.selectionBegin>base?state.selectionBegin-base:0;
            size_t b=state.selectionEnd>base?state.selectionEnd-base:0;
            bool selected=input&&input->HasSelection()&&a<b;
            if(!selected||b<=pos||a>=end)ranges.push_back({pos,end});
            else {if(pos<a)ranges.push_back({pos,std::min(a,end)});if(b<end)ranges.push_back({std::max(b,pos),end});}
            float y=origin.y+(float)std::count(text.begin(),text.begin()+line,'\n')*ImGui::GetTextLineHeight();
            for(auto range:ranges) {
                if(h.monospace&&codeFont)ImGui::PushFont(codeFont,ImGui::GetFontSize());
                float x=origin.x+ImGui::CalcTextSize(text.data()+line,text.data()+range.first).x;
                ImVec2 p(x,y),size=ImGui::CalcTextSize(text.data()+range.first,text.data()+range.second);
                draw->AddRectFilled(p,ImVec2(x+size.x,y+ImGui::GetTextLineHeight()),ImGui::GetColorU32(h.background));
                int vertex=draw->VtxBuffer.Size;
                draw->AddText(p,ImGui::GetColorU32(h.foreground),text.data()+range.first,text.data()+range.second);
                if(h.bold)draw->AddText(ImVec2(x+.5f,y),ImGui::GetColorU32(h.foreground),text.data()+range.first,text.data()+range.second);
                if(h.italic)for(int i=vertex;i<draw->VtxBuffer.Size;++i)draw->VtxBuffer[i].pos.x+=(y+ImGui::GetTextLineHeight()-draw->VtxBuffer[i].pos.y)*.15f;
                if(h.monospace&&codeFont)ImGui::PopFont();
            }
            pos=LineEnd(text,pos);
        }
    }
    draw->PopClipRect();
}
// Screen position of a source offset inside the source box (the box's own child window, see DecorateEditor).
bool EditorPoint(const std::string& text,size_t base,size_t offset,ImGuiID id,ImVec2& out) {
    auto* parent=ImGui::GetCurrentWindow();ImGuiWindow* child=nullptr;
    for(auto* candidate:parent->DC.ChildWindows)if(candidate->ChildId==id)child=candidate;
    if(!child||offset<base||offset-base>text.size())return false;
    auto* input=ImGui::GetInputTextState(id);
    float scrollX=input?input->Scroll.x:0.f;
    size_t pos=offset-base,line=LineStart(text,pos);
    out.x=child->Pos.x+ImGui::GetStyle().FramePadding.x-scrollX+ImGui::CalcTextSize(text.data()+line,text.data()+pos).x;
    out.y=child->Pos.y+ImGui::GetStyle().FramePadding.y-child->Scroll.y+(float)std::count(text.begin(),text.begin()+line,'\n')*ImGui::GetTextLineHeight();
    return true;
}
// ImGui only draws the selection of the ACTIVE input. While the toolbar is open the input may be inactive
// (a toolbar button was clicked), but the selection it will act on must stay visible.
void DrawStoredSelection(const std::string& text,size_t base,size_t begin,size_t end,ImGuiID id) {
    auto* parent=ImGui::GetCurrentWindow();ImGuiWindow* child=nullptr;
    for(auto* candidate:parent->DC.ChildWindows)if(candidate->ChildId==id)child=candidate;
    if(!child||begin<base||end<=begin||end-base>text.size())return;
    auto* input=ImGui::GetInputTextState(id);
    float scrollX=input?input->Scroll.x:0.f,lh=ImGui::GetTextLineHeight();
    ImVec2 origin(child->Pos.x+ImGui::GetStyle().FramePadding.x-scrollX,child->Pos.y+ImGui::GetStyle().FramePadding.y-child->Scroll.y);
    auto* draw=child->DrawList;draw->PushClipRect(child->InnerClipRect.Min,child->InnerClipRect.Max,true);
    ImU32 color=ImGui::GetColorU32(ImGuiCol_TextSelectedBg);
    size_t a=begin-base,b=end-base,pos=a;
    size_t lineIndex=(size_t)std::count(text.begin(),text.begin()+LineStart(text,a),'\n');
    while(pos<b) {
        size_t line=LineStart(text,pos),nl=text.find('\n',pos),lineEnd=nl==std::string::npos?text.size():nl,stop=std::min(b,lineEnd);
        float x0=origin.x+ImGui::CalcTextSize(text.data()+line,text.data()+pos).x;
        float x1=origin.x+ImGui::CalcTextSize(text.data()+line,text.data()+stop).x;
        if(stop<b)x1+=ImGui::CalcTextSize(" ").x; // the selected line break
        float y=origin.y+(float)lineIndex*lh;
        draw->AddRectFilled(ImVec2(x0,y),ImVec2(x1,y+lh),color);
        if(nl==std::string::npos||stop>=b)break;
        pos=nl+1;++lineIndex;
    }
    draw->PopClipRect();
}
}
bool MarkdownWidget(MarkdownDocument& d,MarkdownWidgetState& state,const MarkdownPolicy& p,const MarkdownServices& services) {
    uint64_t original=d.version;StableIdScope documentIdScope(d.id);
    if(state.boundDocument!=d.id){state=MarkdownWidgetState{};state.boundDocument=d.id;}
    auto refreshHighlights=[&](){if(p.automaticHighlight&&!p.immutable&&state.highlightVersion!=d.version){state.highlightCache=MarkdownHighlights(d.source);state.highlightVersion=d.version;}};
    refreshHighlights();
    bool author=MarkdownCanEdit(d,p);
    const char* names[]={"Heading 1","Heading 2","Heading 3","Heading 4","Paragraph","Bullet list","Numbered list","Checklist task","Divider","Table","Fenced code","Link","Image","Object link"};
    if(p.mode==MarkdownMode::Editor&&p.showEditor) {
        ImGui::BeginDisabled(!author);
        // The editor is ONE source box for the whole document that fills the available area. The block level
        // controls live in a gutter on the left of the box, aligned with the first line of every block: a '+' that
        // inserts a block there (right-click it for delete / move / split / merge) and a last '+' that appends.
        // There is no per-block list and no per-block edit button anymore.
        state.activeBlock=0;
        const ImGuiStyle& style=ImGui::GetStyle();
        const auto blocks=d.blocks;
        bool reload=state.bufferVersion!=d.version;
        if(reload){state.editBuffer=d.source;state.bufferVersion=d.version;}
        if(state.editBuffer.capacity()<256)state.editBuffer.reserve(256);
        EditorCallbackData cb{&state,0};
        ImFont* sourceFont=nullptr;
        if(services.renderer){RendererScope fontContext(services.renderer);sourceFont=RichMd::GetCodeFont().font;}
        struct SourceFontScope { bool active; explicit SourceFontScope(ImFont* font):active(font!=nullptr){if(active)ImGui::PushFont(font,ImGui::GetFontSize());}~SourceFontScope(){if(active)ImGui::PopFont();} };
        // Keep source/caret advances monospaced, including fenced interiors; the
        // per-token bold/italic decoration never changes those input advances.
        SourceFontScope sourceFontScope(sourceFont);
        ImGuiInputTextFlags flags=ImGuiInputTextFlags_CallbackResize|ImGuiInputTextFlags_CallbackAlways|ImGuiInputTextFlags_AllowTabInput|ImGuiInputTextFlags_NoUndoRedo;
        ImGuiID sourceId=ImGui::GetID("##source");
        if(reload)if(auto* input=ImGui::GetInputTextState(sourceId))input->ReloadUserBufAndKeepSelection();
        // Height: the whole available area. A footer row (status text / "Format selected text") is only reserved while it
        // has something to show, never while the mouse is dragging a selection in the box.
        const float gutterWidth=ImGui::CalcTextSize("+").x+style.FramePadding.x*2.f+style.ItemInnerSpacing.x;
        const bool previousSelection=state.selectionBegin<state.selectionEnd&&state.selectionEnd<=d.source.size();
        const bool selecting=ImGui::GetActiveID()==sourceId&&(ImGui::IsMouseDown(0)||ImGui::IsMouseReleased(0));
        const bool showFormatButton=previousSelection&&!state.formatToolbarOpen&&!selecting;
        const bool showFooter=showFormatButton||!state.status.empty();
        const float boxHeight=p.showPreview?180.f:-(showFooter?ImGui::GetFrameHeightWithSpacing():FLT_MIN);
        ImGui::Indent(gutterWidth);
        bool edited=ImGui::InputTextMultiline("##source",state.editBuffer.data(),state.editBuffer.capacity()+1,ImVec2(-FLT_MIN,boxHeight),flags,EditorCallback,&cb);
        ImGui::Unindent(gutterWidth);
        if(edited) {
            state.editBuffer.resize(std::char_traits<char>::length(state.editBuffer.c_str()));
            // Replace only the part that differs (common prefix / suffix, on UTF-8 boundaries) so that the untouched
            // blocks keep their identity (and so does the target of an open '+' menu).
            const std::string& oldText=d.source;const std::string& newText=state.editBuffer;
            size_t a=0;while(a<oldText.size()&&a<newText.size()&&oldText[a]==newText[a])++a;
            size_t tail=0;while(tail<oldText.size()-a&&tail<newText.size()-a&&oldText[oldText.size()-1-tail]==newText[newText.size()-1-tail])++tail;
            size_t b=oldText.size()-tail;
            while(a>0&&!Boundary(oldText,a))--a;
            while(b<oldText.size()&&!Boundary(oldText,b))++b;
            const size_t newEnd=newText.size()-(oldText.size()-b);
            const std::string replacement=newText.substr(a,newEnd-a);
            ReplaceMarkdown(d,p,state.bufferVersion,a,b,replacement,"Edit source");
            // Whatever the document accepted is what the box shows next (a rejected edit is rolled back).
            state.editBuffer=d.source;state.bufferVersion=d.version;
            state.status.clear();
        }
        // Item state of the source box, captured before anything else changes "the last item".
        const bool inputActive=ImGui::GetActiveID()==sourceId,inputHovered=ImGui::IsItemHovered();
        const ImVec2 inputMin=ImGui::GetItemRectMin(),inputMax=ImGui::GetItemRectMax();
        // Undo / redo live here (the source box runs with NoUndoRedo: the document owns the history).
        // Active while the source box is being edited, or while this widget's window has the focus and no other item is active.
        if(author&&!edited&&(inputActive||(ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows)&&ImGui::GetActiveID()==0))) {
            bool redo=ImGui::IsKeyChordPressed(ImGuiMod_Ctrl|ImGuiKey_Y,ImGuiInputFlags_Repeat)||ImGui::IsKeyChordPressed(ImGuiMod_Ctrl|ImGuiMod_Shift|ImGuiKey_Z,ImGuiInputFlags_Repeat);
            bool undo=!redo&&ImGui::IsKeyChordPressed(ImGuiMod_Ctrl|ImGuiKey_Z,ImGuiInputFlags_Repeat);
            if((undo||redo)&&(undo?UndoMarkdown(d,p):RedoMarkdown(d,p))) {
                state.selectionBegin=state.selectionEnd=0;state.formatToolbarOpen=false;
                // the source box reloads on the next frame (bufferVersion != version)
            }
        }
        refreshHighlights();
        const std::string& boxText=state.editBuffer;const size_t boxBase=0;
        if(p.automaticHighlight&&!p.immutable)DecorateEditor(boxText,boxBase,state,sourceId,sourceFont);
        // ---- gutter: block level controls, aligned with the first line of each block, scrolling with the box
        const ImVec2 afterInput=ImGui::GetCursorScreenPos();
        MarkdownId remove=0,move=0,before=0,merge=0,split=0;
        if(ImGuiWindow* parent=ImGui::GetCurrentWindow()) {
            ImGuiWindow* child=nullptr;
            for(auto* candidate:parent->DC.ChildWindows)if(candidate->ChildId==sourceId)child=candidate;
            if(child) {
                const float lineHeight=ImGui::GetTextLineHeight();
                const float top=child->Pos.y+style.FramePadding.y-child->Scroll.y;
                const float gutterX=inputMin.x-gutterWidth;
                size_t line=0,scanned=0;
                auto lineOf=[&](size_t offset){const size_t stop=std::min(offset,d.source.size());for(;scanned<stop;++scanned)if(d.source[scanned]=='\n')++line;return line;};
                // A '+' button on the given line; the row (gutter + box) brightens it. False when the line is not fully visible.
                auto plus=[&](size_t atLine,bool& clicked,bool& rightClicked) {
                    clicked=rightClicked=false;
                    const float y=top+(float)atLine*lineHeight;
                    if(y<inputMin.y||y+lineHeight>inputMax.y)return false;
                    ImGui::SetCursorScreenPos(ImVec2(gutterX,y));
                    const bool rowHover=ImGui::IsMouseHoveringRect(ImVec2(gutterX,y),ImVec2(inputMax.x,y+lineHeight));
                    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,style.Alpha*(rowHover?1.f:.3f));
                    clicked=ImGui::SmallButton("+");
                    rightClicked=ImGui::IsItemClicked(ImGuiMouseButton_Right);
                    ImGui::PopStyleVar();
                    return true;
                };
                size_t lastBlockLine=0;
                for(size_t i=0;i<blocks.size();++i) {
                    const auto& block=blocks[i];
                    const size_t blockLine=lineOf(block.begin);lastBlockLine=blockLine;
                    PushStable(block.id);
                    bool clicked,rightClicked;
                    if(plus(blockLine,clicked,rightClicked)) {
                        ImGui::SetItemTooltip("Insert a block here (right-click: delete / move / split / merge this block)");
                        if(clicked){state.insertBefore=block.id;ImGui::OpenPopup("Insert");}
                        if(rightClicked)ImGui::OpenPopup("Structure");
                    }
                    // The popups are submitted even when their button is scrolled out of view, so an open menu survives scrolling.
                    if(ImGui::BeginPopup("Insert")) {
                        for(int k=0;k<14;++k)if(ImGui::MenuItem(names[k])){InsertMarkdown(d,p,state.insertBefore,MarkdownComponentSource((MarkdownComponent)k));ImGui::CloseCurrentPopup();break;}
                        ImGui::EndPopup();
                    }
                    if(ImGui::BeginPopup("Structure")) {
                        bool range=state.selectionBegin!=state.selectionEnd;
                        bool covered=!range||(state.selectionBegin<=block.begin&&state.selectionEnd>=block.end);
                        ImGui::BeginDisabled(!covered);
                        if(ImGui::MenuItem("Delete block"))remove=block.id;
                        if(ImGui::MenuItem("Move up",nullptr,false,i>0)){move=block.id;before=blocks[i-1].id;}
                        if(ImGui::MenuItem("Move down",nullptr,false,i+1<blocks.size())){move=block.id;before=i+2<blocks.size()?blocks[i+2].id:d.sentinelId;}
                        if(ImGui::MenuItem("Split at safe caret boundary",nullptr,false,!range&&block.kind!=MarkdownBlockKind::Divider))split=block.id;
                        if(ImGui::MenuItem("Merge next compatible block",nullptr,false,i+1<blocks.size()&&block.kind==blocks[i+1].kind&&block.kind!=MarkdownBlockKind::Divider&&(!range||state.selectionEnd>=blocks[i+1].end)))merge=block.id;
                        ImGui::EndDisabled();
                        ImGui::EndPopup();
                    }
                    PopStable();
                    if(d.version!=original)break;
                }
                if(d.version==original) {
                    // The append sentinel: on the first line after the last block (the line below the text when it does not end with a newline).
                    size_t sentinelLine=lineOf(d.source.size());
                    if(!blocks.empty()&&sentinelLine<=lastBlockLine)sentinelLine=lastBlockLine+1;
                    PushStable(d.sentinelId);
                    bool clicked,rightClicked;
                    if(plus(sentinelLine,clicked,rightClicked)) {
                        ImGui::SetItemTooltip("Append a block at the end");
                        if(clicked)ImGui::OpenPopup("Append");
                    }
                    if(ImGui::BeginPopup("Append")) {
                        for(int k=0;k<14;++k)if(ImGui::MenuItem(names[k])){InsertMarkdown(d,p,d.sentinelId,MarkdownComponentSource((MarkdownComponent)k));break;}
                        ImGui::EndPopup();
                    }
                    PopStable();
                }
            }
        }
        // Back below the box. When nothing follows inside the widget the cursor stays on the box bottom edge (a cursor
        // beyond the window content without a following item is an ImGui error and would add a scroll range).
        ImGui::SetCursorScreenPos((showFooter||p.showPreview)?afterInput:ImVec2(afterInput.x,afterInput.y-style.ItemSpacing.y));
        const bool hasSelection=state.selectionBegin<state.selectionEnd&&state.selectionEnd<=d.source.size();
        if(!hasSelection)state.formatToolbarOpen=false;
        if(hasSelection) {
            // The toolbar opens when a mouse selection is released in the source box. It never takes the
            // focus, so the selection stays live: Delete / Ctrl+C / Ctrl+X / typing act on it at once.
            if(ImGui::IsMouseReleased(0)&&inputActive)state.formatToolbarOpen=true;
        }
        if(state.formatToolbarOpen) {
            // Any key press closes it, except while the toolbar itself is being used (its URL field, its color picker).
            bool keyPressed=ImGui::IsKeyPressed(ImGuiKey_Escape,false);
            for(int k=ImGuiKey_Tab;!keyPressed&&k<=ImGuiKey_KeypadEqual;++k) {
                if((k>=ImGuiKey_LeftCtrl&&k<=ImGuiKey_RightSuper)||k==ImGuiKey_Menu)continue; // modifiers alone do not count
                keyPressed=ImGui::IsKeyPressed((ImGuiKey)k,false);
            }
            if(keyPressed&&(!state.formatToolbarFocused||ImGui::IsKeyPressed(ImGuiKey_Escape,false)))state.formatToolbarOpen=false;
            // A click outside the source box and the toolbar closes it too (unless one of its popups is open).
            if(ImGui::IsMouseClicked(0)&&!inputHovered&&!state.formatToolbarHovered&&!ImGui::IsPopupOpen("",ImGuiPopupFlags_AnyPopupId))state.formatToolbarOpen=false;
        }
        state.formatToolbarFocused=state.formatToolbarHovered=false;
        if(state.formatToolbarOpen&&hasSelection) {
            if(!inputActive)DrawStoredSelection(boxText,boxBase,state.selectionBegin,state.selectionEnd,sourceId);
            // Placed just under the end of the selection (above its line when there is no room below), so the selection stays visible.
            ImVec2 endPoint;float lineHeight=ImGui::GetTextLineHeight();
            bool anchored=EditorPoint(boxText,boxBase,state.selectionEnd,sourceId,endPoint)&&
                endPoint.y>=inputMin.y&&endPoint.y+lineHeight<=inputMax.y&&endPoint.x>=inputMin.x&&endPoint.x<=inputMax.x;
            if(anchored) {
                const ImGuiStyle& style=ImGui::GetStyle();
                const ImGuiViewport* viewport=ImGui::GetWindowViewport();
                float width=ImGui::GetFontSize()*27.f,height=ImGui::GetFrameHeightWithSpacing()*3.f+style.WindowPadding.y*2.f;
                ImVec2 pos(endPoint.x+4.f,endPoint.y+lineHeight+2.f);
                if(pos.y+height>viewport->WorkPos.y+viewport->WorkSize.y)pos.y=endPoint.y-height-2.f;
                pos.x=std::max(viewport->WorkPos.x,std::min(pos.x,viewport->WorkPos.x+viewport->WorkSize.x-width));
                pos.y=std::max(viewport->WorkPos.y,pos.y);
                ImGui::SetNextWindowViewport(viewport->ID);
                ImGui::SetNextWindowPos(pos);
                ImGuiWindowFlags toolbarFlags=ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar|
                    ImGuiWindowFlags_NoScrollWithMouse|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoDocking|
                    ImGuiWindowFlags_NoFocusOnAppearing|ImGuiWindowFlags_NoNavFocus;
                if(ImGui::Begin("##sv_md_format_toolbar",nullptr,toolbarFlags)) {
                    // A window that was hidden is behind the (since focused) editor window: keep the toolbar in front of it.
                    ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
                    auto format=[&](MarkdownFormat f,const std::string& arg=""){FormatMarkdown(d,p,d.version,state.selectionBegin,state.selectionEnd,f,arg);state.selectionBegin=state.selectionEnd=0;state.formatToolbarOpen=false;};
                    if(ImGui::Button("Bold"))format(MarkdownFormat::Bold);
                    ImGui::SameLine();if(ImGui::Button("Italic"))format(MarkdownFormat::Italic);
                    ImGui::SameLine();if(ImGui::Button("Code"))format(MarkdownFormat::Code);
                    ImGui::SameLine();if(ImGui::Button("Copy")){ImGui::SetClipboardText(d.source.substr(state.selectionBegin,state.selectionEnd-state.selectionBegin).c_str());state.formatToolbarOpen=false;}
                    ImGui::SameLine();if(ImGui::Button("Delete")){ReplaceMarkdown(d,p,d.version,state.selectionBegin,state.selectionEnd,"","Delete selection");state.selectionBegin=state.selectionEnd=0;state.formatToolbarOpen=false;}
                    ImGui::SetNextItemWidth(ImGui::GetFontSize()*10.f);
                    ImGui::ColorEdit3("##color",state.color);
                    ImGui::SameLine();
                    if(ImGui::Button("Apply color")){char color[8];std::snprintf(color,sizeof(color),"#%02X%02X%02X",(int)(state.color[0]*255+.5f),(int)(state.color[1]*255+.5f),(int)(state.color[2]*255+.5f));format(MarkdownFormat::Color,color);}
                    ImGui::SetNextItemWidth(ImGui::GetFontSize()*16.f);
                    ImGui::InputText("##link",state.linkTarget,sizeof(state.linkTarget));
                    ImGui::SameLine();
                    if(ImGui::Button("Link"))format(MarkdownFormat::Link,state.linkTarget);
                    state.formatToolbarFocused=ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
                    state.formatToolbarHovered=ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows|ImGuiHoveredFlags_AllowWhenBlockedByPopup);
                }
                ImGui::End();
            }
        }
        // ---- footer (only while it has something to show) and the structural commands chosen in the gutter menus
        if(showFooter) {
            ImGui::AlignTextToFramePadding();
            if(!state.status.empty()){ImGui::TextDisabled("%s",state.status.c_str());if(showFormatButton)ImGui::SameLine();}
            if(showFormatButton&&ImGui::Button("Format selected text"))state.formatToolbarOpen=true;
        }
        if(remove)RemoveMarkdownBlock(d,p,remove);
        if(move)MoveMarkdownBlock(d,p,move,before);
        if(split)state.status=SplitMarkdownBlock(d,p,split,state.caret)?"Block split":"Caret is not a safe structural split boundary";
        if(merge)state.status=MergeMarkdownBlock(d,p,merge)?"Blocks merged":"Blocks are not structurally compatible";
        ImGui::EndDisabled();
        if(p.showPreview)ImGui::SeparatorText("Raw markdown preview");
    }
    if(p.showPreview&&services.renderer) {
        RichMd::RawRenderHooks hooks;hooks.requireControlForLinks=p.mode==MarkdownMode::Editor;hooks.restrictedHtml=true;hooks.plainCode=true;
        hooks.parserFlags=MarkdownParserFlags;
        std::exception_ptr callbackException;
        std::vector<MarkdownTask> toggles;
        if(MarkdownCanEdit(d,p,true))hooks.onTaskToggle=[&](size_t marker,bool){for(const auto& task:d.tasks)if(task.marker==marker){toggles.push_back(task);break;}};
        hooks.onOpenLink=[&](const std::string& url){
            try {
                if(IsMarkdownWebUrl(url)){if(services.openWebUrl)services.openWebUrl(url);else RichMd::OnOpenLink_Default(url);}
                else if(services.actions)QueueMarkdownCommand(url,*services.actions,state.queuedCommands);
            } catch(...) {callbackException=std::current_exception();}
        };
        hooks.onImage=[&](const std::string& path)->std::optional<RichMd::MarkdownImage>{
            if(!services.images||!services.image)return std::nullopt;MarkdownImageAsset image;
            if(!ReadMarkdownImage(path,*services.images,image))return std::nullopt;
            try{return services.image(image);}catch(...){callbackException=std::current_exception();return std::nullopt;}
        };
        refreshHighlights();
        if(p.automaticHighlight&&!p.immutable)for(auto& h:state.highlightCache)hooks.highlights.push_back({h.begin,h.end,h.foreground,h.background,h.monospace});
        RendererScope rendererScope(services.renderer);
        rendererScope.Install(&hooks);RichMd::RenderRaw(d.source);
        if(callbackException)std::rethrow_exception(callbackException);
        for(auto& task:toggles)ToggleMarkdownTask(d,p,task);
    } else if(p.showPreview)ImGui::TextDisabled("Markdown renderer context required");
    return original!=d.version;
}
}