#include "sv/sv_markdown.h"
#include <iostream>
#include <fstream>
#include <set>
#include <stdexcept>
#include <algorithm>
#include <cmath>
using namespace SvImGui;
static int failures=0;
#define CHECK(x) do {if(!(x)){std::cerr<<__LINE__<<": " #x "\n";++failures;}} while(0)
int main() {
    uint64_t next=100;
    auto ids=[&](){return next++;};
    MarkdownPolicy editor;editor.mode=MarkdownMode::Editor;
    MarkdownPolicy reduced;reduced.mode=MarkdownMode::ReducedEdit;
    MarkdownPolicy render;
    MarkdownDocument d;
    std::string source="  - [ ] duplicate\r\n  - [X] duplicate\r\n\r\n```cpp\r\n- [ ] fake\r\n\r\n**plain**\r\n```\r\n\r\n---\r\n\r\n#\r\n\r\ntext\r\n";
    CHECK(InitializeMarkdown(d,1,source,ids));
    CHECK(d.tasks.size()==2);
    CHECK(d.blocks.size()==5);
    CHECK(!d.blocks[0].children.empty());
    CHECK(d.blocks[1].kind==MarkdownBlockKind::Code);
    CHECK(d.source.substr(d.blocks[1].begin,d.blocks[1].end-d.blocks[1].begin)=="```cpp\r\n- [ ] fake\r\n\r\n**plain**\r\n```\r\n\r\n");
    CHECK(d.source.substr(d.blocks[2].begin,3)=="---");
    auto first=d.tasks[0],second=d.tasks[1];auto block=d.blocks[0].id;
    CHECK(!ToggleMarkdownTask(d,render,first));
    CHECK(ToggleMarkdownTask(d,reduced,second));
    CHECK(std::find(d.undo.back().targets.begin(),d.undo.back().targets.end(),second.id)!=d.undo.back().targets.end());
    CHECK(std::find(d.undo.back().targets.begin(),d.undo.back().targets.end(),block)!=d.undo.back().targets.end());
    auto expected=source;expected[second.marker]=' ';
    CHECK(d.source==expected);
    auto stableTask=d.tasks[1].id;CHECK(stableTask==second.id);
    CHECK(ToggleMarkdownTask(d,reduced,d.tasks[1]));CHECK(d.source[second.marker]=='X');
    CHECK(d.tasks[1].id==stableTask);CHECK(UndoMarkdown(d,reduced));CHECK(d.source==expected);
    CHECK(d.blocks[0].id==block);
    CHECK(!ToggleMarkdownTask(d,reduced,first));
    CHECK(UndoMarkdown(d,reduced));CHECK(d.source==source);
    CHECK(RedoMarkdown(d,reduced));CHECK(d.source==expected);
    reduced.immutable=true;CHECK(!UndoMarkdown(d,reduced));CHECK(!ToggleMarkdownTask(d,reduced,d.tasks[0]));
    CHECK(!ReplaceMarkdown(d,reduced,d.version,0,0,"bad"));
    render.renderOnlyTaskToggle=true;CHECK(ToggleMarkdownTask(d,render,d.tasks[0]));
    CHECK(!InsertMarkdown(d,render,0,"bad"));CHECK(!RemoveMarkdownBlock(d,render,block));
    CHECK(InitializeMarkdown(d,2,"One\n\nTwo\n\nThree\n",ids));
    auto a=d.blocks[0].id,b=d.blocks[1].id,c=d.blocks[2].id;
    CHECK(InsertMarkdown(d,editor,a,"# New"));CHECK(d.blocks.size()==4);
    CHECK(d.blocks[1].id==a&&d.blocks[2].id==b&&d.blocks[3].id==c);
    CHECK(UndoMarkdown(d,editor));CHECK(d.blocks.size()==3&&d.blocks[0].id==a);
    CHECK(MoveMarkdownBlock(d,editor,c,a));CHECK(d.blocks[0].id==c&&d.blocks[1].id==a);
    CHECK(UndoMarkdown(d,editor));CHECK(d.blocks[0].id==a);
    CHECK(RemoveMarkdownBlock(d,editor,b));CHECK(d.blocks.size()==2&&d.blocks[1].id==c);
    CHECK(UndoMarkdown(d,editor));CHECK(MergeMarkdownBlock(d,editor,a));CHECK(d.source.find("One Two")!=std::string::npos);
    CHECK(UndoMarkdown(d,editor));CHECK(SplitMarkdownBlock(d,editor,a,1));CHECK(d.blocks.size()==4);
    CHECK(UndoMarkdown(d,editor));
    CHECK(FormatMarkdown(d,editor,d.version,0,3,MarkdownFormat::Color,"#FF0000"));
    CHECK(d.source.find("<span data-md-color='#FF0000'>One</span>")==0);
    CHECK(!FormatMarkdown(d,editor,d.version,0,3,MarkdownFormat::Color,"red' onclick='x"));
    auto safe=d.source;auto safeVersion=d.version;
    CHECK(!ReplaceMarkdown(d,editor,d.version,0,0,"<script>alert(1)</script>"));
    CHECK(d.source==safe&&d.version==safeVersion);
    CHECK(!ReplaceMarkdown(d,editor,d.version,0,0,"<img src='x' onerror='evil'>"));
    CHECK(!ReplaceMarkdown(d,editor,d.version,0,0,"<span data-md-color='#ff0000' onclick='evil'>x</span>"));
    CHECK(!ReplaceMarkdown(d,editor,d.version,0,0,"<span data-md-color='#ff0000'>"));
    CHECK(!ReplaceMarkdown(d,editor,d.version,0,0,"</span>"));
    CHECK(!InitializeMarkdown(d,99,"<script>evil</script>",ids));CHECK(d.source==safe);
    CHECK(InitializeMarkdown(d,2,"`<script>literal</script>`\n\n```html\n<img src='literal'>\n```\n\n&lt;script&gt;\n\n<https://example.com>\n\n<span data-md-color='#123456'>a<span data-md-color='#ABCDEF'>b</span>c</span>",ids));
    CHECK(!ReplaceMarkdown(d,editor,d.version-1,0,0,"bad"));
    CHECK(InitializeMarkdown(d,3,u8"αβ\n\nGamma",ids));
    CHECK(!ReplaceMarkdown(d,editor,d.version,1,2,"x"));
    CHECK(FullySelectedMarkdownBlocks(d,1,d.source.size()).size()==1);
    CHECK(InsertMarkdown(d,editor,0,"- outer\n\n  - inner\n\n```text\n\nline\n\n```"));
    CHECK(d.blocks.back().kind==MarkdownBlockKind::Code);
    CHECK(InitializeMarkdown(d,4,"---\n\n***\n\n#\n\n```\n```\n\nlast",ids));
    CHECK(d.blocks.size()==5);CHECK(d.blocks[3].kind==MarkdownBlockKind::Code);
    CHECK(d.source.substr(d.blocks[4].begin)=="last");
    CHECK(InitializeMarkdown(d,5,"Same\n\nSame\n\n```text\nbody\n\nbody\n```\n\n| A | B |\n| --- | --- |\n| x | y |\n",ids));
    CHECK(d.blocks.size()==4);
    std::vector<MarkdownId> order;for(auto& block:d.blocks)order.push_back(block.id);
    for(int step=0;step<24;++step) {
        MarkdownId last=order.back();order.pop_back();order.insert(order.begin(),last);
        CHECK(MoveMarkdownBlock(d,editor,last,d.blocks.front().id));
        CHECK(d.blocks.size()==order.size());
        for(size_t j=0;j<order.size()&&j<d.blocks.size();++j)CHECK(d.blocks[j].id==order[j]);
        auto saved=d.source;auto insertedBefore=d.blocks[1].id;
        CHECK(InsertMarkdown(d,editor,insertedBefore,"# Inserted"));
        CHECK(d.blocks[2].id==insertedBefore);
        CHECK(UndoMarkdown(d,editor));CHECK(d.source==saved);
        for(size_t j=0;j<order.size()&&j<d.blocks.size();++j)CHECK(d.blocks[j].id==order[j]);
    }
    auto splitCase=[&](const std::string& text,const std::string& boundary,MarkdownBlockKind kind) {
        CHECK(InitializeMarkdown(d,6,text,ids));CHECK(d.blocks.size()==1);auto id=d.blocks[0].id;
        auto offset=d.source.find(boundary);CHECK(offset!=std::string::npos);
        CHECK(SplitMarkdownBlock(d,editor,id,offset));CHECK(d.blocks.size()==2);
        if(d.blocks.size()==2){CHECK(d.blocks[0].id==id);CHECK(d.blocks[0].kind==kind&&d.blocks[1].kind==kind);}
        CHECK(UndoMarkdown(d,editor));CHECK(d.source==text&&d.blocks[0].id==id);
        CHECK(RedoMarkdown(d,editor));bool merged=MergeMarkdownBlock(d,editor,id);
        if(!merged)std::cerr<<"Merge failed for structured kind "<<(int)kind<<": "<<d.source<<"\n";
        CHECK(merged);CHECK(d.blocks.size()==1&&d.blocks[0].id==id);
    };
    splitCase("## Alpha Beta\n","Beta",MarkdownBlockKind::Heading);
    splitCase("```cpp\nfirst\nsecond\n```\n","second",MarkdownBlockKind::Code);
    splitCase("> first\n>\n> second\n","> second",MarkdownBlockKind::Quote);
    splitCase("- first\n  - nested\n- second\n- third\n","- second",MarkdownBlockKind::List);
    splitCase("1. first\n2. second\n3. third\n","2. second",MarkdownBlockKind::List);
    splitCase("| A | B |\n| --- | --- |\n| first | x |\n| second | y |\n","| second",MarkdownBlockKind::Table);
    CHECK(InitializeMarkdown(d,7,"---\n",ids));CHECK(!SplitMarkdownBlock(d,editor,d.blocks[0].id,1));
    CHECK(InitializeMarkdown(d,8,"- first\n  - nested\n- second\n",ids));
    auto listId=d.blocks[0].id;auto item1=d.blocks[0].children[0].id,item2=d.blocks[0].children[1].id;
    auto originalList=d.source;
    CHECK(!SplitMarkdownBlock(d,editor,listId,d.source.find("nested")));
    CHECK(MoveMarkdownBlock(d,editor,item2,item1));
    CHECK(d.blocks[0].children[0].id==item2&&d.blocks[0].children[1].id==item1);
    CHECK(UndoMarkdown(d,editor));CHECK(d.source==originalList);
    CHECK(InitializeMarkdown(d,9,"a\n```\nb\n",ids));
    CHECK(FormatMarkdown(d,editor,d.version,0,d.source.size(),MarkdownFormat::Code));
    CHECK(d.source.compare(0,4,"````")==0);
    auto oldVersion=d.version;CHECK(InitializeMarkdown(d,9,"replacement",ids));CHECK(d.version>oldVersion);
    CHECK(!ReplaceMarkdown(d,editor,oldVersion,0,1,"stale"));
    d.editable=false;
    CHECK(!MarkdownCanEdit(d,editor));
    CHECK(!ReplaceMarkdown(d,editor,d.version,0,1,"blocked"));
    CHECK(InitializeMarkdown(d,9,"read-only replacement",ids));
    CHECK(!d.editable&&!MarkdownCanEdit(d,editor));
    d.editable=true;
    MarkdownCommand command;
    CHECK(ParseMarkdownCommand("cmd://open?id=%E4%BD%A0%20x",command));CHECK(command.id==u8"你 x");
    CHECK(!ParseMarkdownCommand("cmd://open?id=x&id=y",command));
    CHECK(!ParseMarkdownCommand("cmd://open?id=",command));
    CHECK(!ParseMarkdownCommand("cmd://open?id=%C0%80",command));
    CHECK(!ParseMarkdownCommand("cmd://open?id=%00",command));
    CHECK(!ParseMarkdownCommand("cmd://open?x=1",command));
    CHECK(!ParseMarkdownCommand("cmd://open?id=x#fragment",command));
    CHECK(IsMarkdownWebUrl("HTTPS://example.com/a"));CHECK(!IsMarkdownWebUrl("javascript:alert(1)"));
    CHECK(!IsMarkdownWebUrl("https:///a"));CHECK(!IsMarkdownWebUrl("http://x\\..\\calc.exe"));
    std::vector<MarkdownCommand> queue;int called=0;MarkdownActionRegistry registry;
    registry["open"]=[&](const std::string& id){CHECK(id=="opaque");++called;};
    CHECK(QueueMarkdownCommand("cmd://open?id=opaque",registry,queue));CHECK(called==0);
    CHECK(!QueueMarkdownCommand("cmd://unknown?id=opaque",registry,queue));
    DispatchMarkdownCommands(queue,registry);CHECK(called==1&&queue.empty());
    DispatchMarkdownCommands(queue,registry);CHECK(called==1);
    auto highlights=MarkdownHighlights("# Header\n\n```cpp\n**not syntax**\n```\n\n**yes**");
    CHECK(!highlights.empty());for(auto& h:highlights)CHECK(!(h.begin>=17&&h.begin<32));
    auto dir=std::filesystem::temp_directory_path()/("sv-markdown-"+std::to_string(next++));
    std::filesystem::create_directories(dir);
    {std::ofstream image(dir/"pixel.ppm",std::ios::binary);image<<"P6\n1 1\n255\n";image.put(0);image.put(0);image.put(0);}
    MarkdownImagePolicy images;images.approvedRoots.push_back(dir);MarkdownImageAsset asset;
    CHECK(ReadMarkdownImage("pixel.ppm",images,asset));CHECK(asset.width==1&&asset.height==1);
    CHECK(!ReadMarkdownImage("https://example.com/a.png",images,asset));
    CHECK(!ReadMarkdownImage("//server/share/a.png",images,asset));
    CHECK(!ReadMarkdownImage("pixel.ppm:evil",images,asset));
    CHECK(!ReadMarkdownImage("../outside.png",images,asset));
    CHECK(!ReadMarkdownImage("%00.png",images,asset));
    images.maxBytes=2;CHECK(!ReadMarkdownImage("pixel.ppm",images,asset));
    images.maxBytes=64ull*1024*1024;images.maxDimension=0;CHECK(!ReadMarkdownImage("pixel.ppm",images,asset));
    std::filesystem::remove_all(dir);
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize=ImVec2(1000,800);io.DeltaTime=1.f/60;io.ConfigInputTrickleEventQueue=false;
    io.BackendFlags|=ImGuiBackendFlags_RendererHasTextures;
    auto* renderer=RichMd::CreateContext();
    RichMd::RawRenderHooks hooks;hooks.restrictedHtml=true;hooks.plainCode=true;
    int opened=0,toggled=0,loaded=0;size_t marker=0;ImVec2 target;float rawWidth=0;
    hooks.onOpenLink=[&](const std::string& url){CHECK(url=="https://example.com");++opened;};
    hooks.onImage=[&](const std::string&)->std::optional<RichMd::MarkdownImage>{++loaded;return std::nullopt;};
    hooks.onTaskToggle=[&](size_t offset,bool){++toggled;marker=offset;};
    auto frame=[&](const std::string& markdown,bool down,bool ctrl) {
        io.AddKeyEvent(ImGuiMod_Ctrl,ctrl);
        io.AddMousePosEvent(target.x+4,target.y+8);io.AddMouseButtonEvent(0,down);
        ImGui::NewFrame();ImGui::SetNextWindowPos(ImVec2(10,10));ImGui::SetNextWindowSize(ImVec2(700,700));
        ImGui::Begin("Raw policy");target=ImGui::GetCursorScreenPos();
        auto* previous=RichMd::SetRawRenderHooks(&hooks);RichMd::RenderRaw(markdown);RichMd::SetRawRenderHooks(previous);
        rawWidth=ImGui::GetItemRectSize().x;
        ImGui::End();ImGui::Render();
    };
    const std::string link="[link](https://example.com)";
    frame(link,false,false);frame(link,true,false);frame(link,false,false);CHECK(opened==1);
    hooks.requireControlForLinks=true;
    frame(link,true,false);frame(link,false,false);CHECK(opened==1);
    frame(link,true,true);frame(link,false,true);CHECK(opened==2);
    frame("- [ ] task",false,false);frame("- [ ] task",true,false);frame("- [ ] task",false,false);
    CHECK(toggled==1&&marker==3);
    frame("iiiiiiii",false,false);
    const float proportionalWidth=rawWidth;
    hooks.highlights.push_back({0,8,ImVec4(1,1,1,1),ImVec4(0,0,0,0),true});
    frame("iiiiiiii",false,false);
    const float monospaceWidth=rawWidth;
    CHECK(std::fabs(monospaceWidth-proportionalWidth)>1.f);
    hooks.highlights.clear();
    {
        // Check real glyphs, not ImGui's replacement character, in text and source/code fonts.
        const std::string multilingual = u8"Αθήνα αβγ Кириллица";
        for (bool bold : {false, true})
            for (bool italic : {false, true}) {
                auto* font=RichMd::GetFont({italic,bold}).font;
                CHECK(font->IsGlyphInFont(0x03B1)); // Greek alpha
                CHECK(font->IsGlyphInFont(0x03AE)); // Greek eta with tonos
                CHECK(font->IsGlyphInFont(0x0416)); // Cyrillic Zhe
            }
        auto* code=RichMd::GetCodeFont().font;
        for (float size : {16.f,24.f}) {
            auto* baked=code->GetFontBaked(size);
            const float cell=baked->GetCharAdvance('M');
            for (ImWchar cp : {ImWchar(0x03B1),ImWchar(0x03AE),ImWchar(0x0416)}) {
                CHECK(baked->FindGlyphNoFallback(cp)!=nullptr);
                CHECK(std::fabs(baked->GetCharAdvance(cp)-cell)<.01f);
            }
        }
        frame(multilingual+" **"+multilingual+"** *"+multilingual+"* `"+multilingual+"`\n\n```\n"+multilingual+"\n```",false,false);
        MarkdownDocument unicodeDocument;
        CHECK(InitializeMarkdown(unicodeDocument,78,multilingual,ids));
        MarkdownWidgetState unicodeState;
        MarkdownServices unicodeServices;unicodeServices.renderer=renderer;
        MarkdownPolicy unicodePolicy;unicodePolicy.mode=MarkdownMode::Editor;
        ImGui::NewFrame();ImGui::Begin("Unicode source and preview");
        MarkdownWidget(unicodeDocument,unicodeState,unicodePolicy,unicodeServices);
        ImGui::End();ImGui::Render();
        CHECK(unicodeDocument.source==multilingual&&unicodeState.editBuffer==multilingual);

        // A host can replace the code font and supply additional fallback assets without changing the widget.
        RichMd::MarkdownOptions options;
        options.fontOptions.codeFontPath="fonts/Roboto/Roboto-Regular.ttf";
        options.fontOptions.mergeFonts={"fonts/Inconsolata-Medium.ttf"};
        auto* custom=RichMd::CreateContext(options);RichMd::SetCurrentContext(custom);
        auto* customCode=RichMd::GetCodeFont().font;
        CHECK(std::string(customCode->GetDebugName()).find("Roboto-Regular")!=std::string::npos);
        CHECK(customCode->IsGlyphInFont(0x03B1));
        // Inconsolata has U+2190 (left arrow), which the bundled Roboto lacks.
        CHECK(customCode->IsGlyphInFont(0x2190));
        RichMd::DestroyContext(custom);RichMd::SetCurrentContext(renderer);
    }
    {
        // An application context can disable autolinks for ordinary rendering;
        // SV's scoped parser dialect must still recognize its required URL set.
        RichMd::MarkdownOptions options;options.autolinks=false;
        auto* noAutolinks=RichMd::CreateContext(options);
        MarkdownDocument document;
        CHECK(InitializeMarkdown(document,77,"https://example.com",ids));
        MarkdownWidgetState state;MarkdownServices api;api.renderer=noAutolinks;
        int clicks=0;
        api.openWebUrl=[&](const std::string& url){CHECK(url=="https://example.com");++clicks;};
        MarkdownPolicy policy;
        ImVec2 at;
        const auto widgetFrame=[&](bool down,bool ctrl) {
            io.AddKeyEvent(ImGuiMod_Ctrl,ctrl);
            io.AddMousePosEvent(at.x+4,at.y+8);io.AddMouseButtonEvent(0,down);
            ImGui::NewFrame();ImGui::SetNextWindowPos(ImVec2(10,10));ImGui::SetNextWindowSize(ImVec2(700,700));
            ImGui::Begin("Scoped markdown dialect");at=ImGui::GetCursorScreenPos();
            MarkdownWidget(document,state,policy,api);
            ImGui::End();ImGui::Render();
        };
        widgetFrame(false,false);widgetFrame(false,false);widgetFrame(true,false);widgetFrame(false,false);
        CHECK(clicks==1);
        CHECK(InitializeMarkdown(document,77,"- [ ] task",ids));
        policy.renderOnlyTaskToggle=true;
        const auto task=document.tasks.front();
        widgetFrame(false,false);widgetFrame(true,false);widgetFrame(false,false);
        CHECK(document.tasks.front().checked);
        CHECK(!document.undo.empty());
        if(!document.undo.empty())
            CHECK(std::find(document.undo.back().targets.begin(),document.undo.back().targets.end(),task.id)!=document.undo.back().targets.end());
        RichMd::DestroyContext(noAutolinks);RichMd::SetCurrentContext(renderer);
    }
    hooks.highlights.push_back({0,30,ImVec4(1,0,0,1),ImVec4(0,0,1,.2f)});
    frame("**highlight**\n\n![Alt](https://blocked.invalid/a.png)\n\n<span data-md-color='#00FF00'>safe</span>\n\n<img src='evil' onerror='x'>\n\n```cpp\n**plain**\n```",false,false);
    CHECK(loaded==1); // HTML <img> never invokes an image loader.
    std::filesystem::create_directories(dir);
    {std::ofstream image(dir/"pixel.ppm",std::ios::binary);image<<"P6\n1 1\n255\n";image.put(0);image.put(0);image.put(0);}
    images.maxDimension=16384;
    CHECK(InitializeMarkdown(d,10,"![safe](pixel.ppm)",ids));
    MarkdownWidgetState widgetState;MarkdownServices services;services.renderer=renderer;services.images=&images;
    services.image=[](const MarkdownImageAsset&)->std::optional<RichMd::MarkdownImage>{throw std::runtime_error("host image failure");};
    auto* other=RichMd::CreateContext();RichMd::SetCurrentContext(renderer);
    RichMd::RawRenderHooks sentinel;RichMd::SetRawRenderHooks(&sentinel);RichMd::SetCurrentContext(other);
    ImGui::NewFrame();ImGui::Begin("Throwing host callback");
    bool threw=false;try{MarkdownWidget(d,widgetState,MarkdownPolicy{},services);}catch(const std::runtime_error&){threw=true;}
    CHECK(threw);CHECK(RichMd::GetCurrentContext()==other);
    RichMd::SetCurrentContext(renderer);CHECK(RichMd::SetRawRenderHooks(nullptr)==&sentinel);
    ImGui::End();ImGui::Render();
    RichMd::DestroyContext(other);RichMd::SetCurrentContext(renderer);
    std::filesystem::remove_all(dir);
    RichMd::DestroyContext(renderer);ImGui::DestroyContext();
    if(failures)std::cerr<<failures<<" markdown failures\n";
    return failures?1:0;
}
