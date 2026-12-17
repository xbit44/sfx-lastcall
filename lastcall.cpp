// Last Call for Spitfire-X. Standalone, read-only caller journal reader.
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#ifdef __FreeBSD__
#include <sys/sysctl.h>
#endif
#endif
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs=std::filesystem;
using std::string;
using std::vector;
using std::runtime_error;
using std::uint64_t;
static void check(bool ok,const string& msg){if(!ok) throw runtime_error(msg);}
static string trim(const string& s){
    auto i=s.find_first_not_of(" \t\r\n");
    return i==string::npos ? "" : s.substr(i,s.find_last_not_of(" \t\r\n")-i+1);
}
static string lower(string s){
    for(auto& ch:s) if(ch>='A'&&ch<='Z') ch=char(ch+32);
    return s;
}
static vector<string> split(const string& s){
    vector<string> parts;
    size_t i=0;
    for(;;){
        auto j=s.find(',',i);
        parts.push_back(trim(s.substr(i,j-i)));
        if(j==string::npos) return parts;
        i=j+1;
    }
}
static int number(const string& s,int bad=-1){
    int v=0;
    auto p=std::from_chars(s.data(),s.data()+s.size(),v);
    return p.ec==std::errc{}&&p.ptr==s.data()+s.size()&&v>=0?v:bad;
}
static fs::path folder(){
#ifdef _WIN32
    std::wstring path(32768,0);
    auto n=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
    check(n&&n<path.size(),"Cannot locate LastCall.exe");
    return fs::path(path.substr(0,n)).parent_path();
#elif defined(__FreeBSD__)
    int mib[]={CTL_KERN,KERN_PROC,KERN_PROC_PATHNAME,-1};
    char path[4096]{};
    size_t n=sizeof(path);
    check(sysctl(mib,4,path,&n,nullptr,0)==0&&n>1,"Cannot locate lastcall");
    return fs::path(path).parent_path();
#else
    return fs::read_symlink("/proc/self/exe").parent_path();
#endif
}
static string read_file(const fs::path& path){
    check(fs::is_regular_file(path)&&fs::file_size(path)<=65536,"Missing or oversized file: "+path.u8string());
    std::ifstream f(path,std::ios::binary);
    check(f.good(),"Cannot read "+path.u8string());
    string s{std::istreambuf_iterator<char>(f),{}};
    check(!s.empty()&&!f.bad(),"Empty or unreadable "+path.u8string());
    return s;
}
struct Config{
    fs::path root,art,out;
    int count,row,alias_width,minsecs;
    bool unique,disconnects,h12,final_gfx,mark_new;
    string date;
    std::set<string> excluded;
    vector<int> palette;
    std::array<int,8> columns{},colors{};
    explicit Config(const fs::path& dir){
        std::map<string,string> kv;
        auto raw=read_file(dir/"lastcall.cfg");
        if(raw.compare(0,3,"\xef\xbb\xbf")==0) raw.erase(0,3);
        std::istringstream input(raw);
        string section;
        for(string line;std::getline(input,line);){
            line=trim(line);
            if(line.empty()||line[0]==';'||line[0]=='#') continue;
            if(line.front()=='['&&line.back()==']'){section=lower(trim(line.substr(1,line.size()-2)));continue;}
            auto eq=line.find('=');
            check(eq!=string::npos,"Expected key=value in lastcall.cfg");
            string k=section+"."+lower(trim(line.substr(0,eq)));
            check(kv.emplace(k,trim(line.substr(eq+1))).second,"Duplicate setting: "+k);
        }
        auto get=[&](string key,string def){
            auto i=kv.find(lower(key));
            if(i==kv.end()) return def;
            auto s=i->second;
            kv.erase(i);
            if(s.size()>=2&&s.front()=='"'&&s.back()=='"') s=s.substr(1,s.size()-2);
            check(s.find('\0')==string::npos,"Invalid setting: "+key);
            return s;
        };
        auto integer=[&](string key,int def,int lo,int hi){
            int x=number(get(key,std::to_string(def)));
            check(x>=lo&&x<=hi,"Out of range: "+key);return x;
        };
        auto choice=[&](string key,string yes,string no){
            string s=lower(get(key,yes));
            check(s==yes||s==no,key+" must be "+yes+" or "+no);
            return s==yes;
        };
        auto board=get("general.SFXPath","");
        if(!board.empty()) root=dir/fs::u8path(board);
        art=dir/fs::u8path(get("general.Template","lastcall-x.ans"));
        out=dir/fs::u8path(get("general.Output","lastcall.ans"));
        check(lower(out.extension().u8string())==".ans","Output must name an .ans file");
        check(!fs::is_symlink(out)&&(!fs::exists(out)||(fs::is_regular_file(out)&&!fs::equivalent(out,art))),
              "Output must be a separate regular file, not the template");
        count=integer("callers.MaxCallers",10,1,24);
        unique=choice("callers.UniqueCallers","yes","no");
        disconnects=choice("callers.IncludeDisconnects","yes","no");
        minsecs=integer("callers.MinimumDuration",0,0,2147483647);
        for(auto& s:split(get("callers.ExcludeCallers",""))) if(!s.empty()) excluded.insert(lower(s));
        h12=choice("display.TimeFormat","12","24");
        date=lower(get("display.DateFormat","mm/dd/yy"));
        check(date=="mm/dd/yy"||date=="dd/mm/yy"||date=="yy/mm/dd","Invalid DateFormat");
        final_gfx=!choice("display.GraphicsMode","login","final");
        for(auto& s:split(get("colors.AliasColors","6,3,2,9,12,14,13,11,10,15"))){
            int v=number(s);check(v>=0&&v<=15,"Invalid AliasColors");palette.push_back(v);
        }
        row=integer("layout.StartRow",12,1,24);
        check(row+count<=25,"Rows must fit above the last terminal line");
        alias_width=integer("layout.AliasWidth",17,1,78);
        const string names[]={"Alias","Date","On","Off","Duration","Graphics","Mode","Node"};
        int defaults[]={4,22,32,41,51,57,65,73};
        int widths[]={alias_width,8,h12?7:5,h12?7:5,3,5,3,3};
        int next=1;
        for(int i=0;i<8;++i){
            if(i) colors[i]=integer("colors."+names[i]+"Color",7,0,15);
            columns[i]=integer("layout."+names[i]+"Column",defaults[i],next,80-widths[i]);
            next=columns[i]+widths[i]+1;
        }
        // Existing custom layouts at columns 1 and 2 have no marker margin.
        const string marker_key="callers.marknewcallers";
        mark_new=(columns[0]>=3 || kv.count(marker_key)!=0) && choice(marker_key,"yes","no");
        check(!mark_new||columns[0]>=3,"MarkNewCallers=Yes requires AliasColumn of at least 3");
        if(!kv.empty()) throw runtime_error("Unrecognized setting: "+kv.begin()->first);
    }
};
static string alias_bytes(const string& logged){
    string out;
    for(size_t i=0;i<logged.size();++i){
        if(logged.compare(i,2,"\\x")==0&&i+3<logged.size()){
            string esc=logged.substr(i+2,2);
            if(esc=="5C"||esc=="7C"||esc=="3C"||esc=="3E"){
                out+=esc=="5C"?'\\':esc=="7C"?'|':esc=="3C"?'<':'>';
                i+=3; continue;
            }
        }
        out+=logged[i];
    }
    return out;
}
static bool valid_time(const string& s){
    return s.size()==8&&s[2]==':'&&s[5]==':'&&number(s.substr(0,2),99)<24&&
        number(s.substr(3,2),99)<60&&number(s.substr(6),99)<60;
}
static bool valid_date(const string& s){
    if(s.size()!=8||s[2]!='-'||s[5]!='-') return false;
    int m=number(s.substr(0,2)),d=number(s.substr(3,2)),y=number(s.substr(6));
    const int days[]={0,31,28,31,30,31,30,31,31,30,31,30,31};
    return m>0&&m<=12&&y>=0&&d>0&&d<=days[m]+(m==2&&y%4==0);
}
static bool gfx(const string& s){
    return s=="ANSI"||s=="ASCII"||s=="IGS"||s=="BIG"||s=="APC";
}
struct Call{
    string alias,date,on,off,node,mode,original="?",last="?";
    uint64_t seconds=0;
    bool disconnected=false,registered=false;
};
// Only a committed registration in this session earns a marker.
static bool registration(const string& line){
    constexpr char prefix[]="New caller registration committed at ";
    constexpr size_t n=sizeof(prefix)-1;
    return line.size()==n+18&&line.compare(0,n,prefix)==0&&line[n+8]==' '&&
           line.back()=='.'&&valid_date(line.substr(n,8))&&valid_time(line.substr(n+9,8));
}
// Work backward from the journal separator. Keep registration local to the record.
static bool parse(const vector<string>& rev,Call& c){
    if(rev.size()<5||rev.back().compare(0,8,"CALLER #")!=0) return false;
    const string& line=rev[rev.size()-2];
    auto pos=line.rfind(" called at ");
    if(!pos||pos==string::npos) return false;
    string raw=line.substr(0,pos);
    c.alias=alias_bytes(raw);
    if(c.alias.size()>256||c.alias.find_first_of("\x1b\r\n")!=string::npos) return false;
    std::istringstream head(line.substr(pos+11));
    string on,using_,node,via,transport,junk;
    if(!(head>>c.on>>on>>c.date>>using_>>node>>c.node>>via>>transport)||head>>junk||
       on!="on"||using_!="using"||node!="Node"||via!="via"||!valid_time(c.on)||
       !valid_date(c.date)||number(c.node)<1||number(c.node)>128||c.node.size()>3) return false;
    if(transport=="SSH.") c.mode="SSH";
    else if(transport=="Telnet.") c.mode="TEL";
    else if(transport=="unknown.") c.mode="?";
    else return false;
    size_t d=rev[0].compare(0,8,"SESSION ")==0?1:0;
    if(rev[d].compare(0,10,"Duration: ")!=0) return false;
    auto duration=rev[d].substr(10);
    if(duration.size()<8||duration[duration.size()-6]!=':'||!valid_time("00"+duration.substr(duration.size()-6))) return false;
    int hours=number(duration.substr(0,duration.size()-6));
    if(hours<0)return false;
    c.seconds=uint64_t(hours)*3600+60*number(duration.substr(duration.size()-5,2))+number(duration.substr(duration.size()-2));
    auto& end=rev[d+1];
    if(end.compare(0,raw.size()+1,raw+" ")!=0)return false;
    auto at=end.rfind(" at ");
    if(at==string::npos||at<=raw.size()||end.size()!=at+25||end.substr(at+12,4)!=" on "||
       end.back()!='.'||!valid_date(end.substr(at+16,8))) return false;
    c.off=end.substr(at+4,8);
    if(!valid_time(c.off))return false;
    auto outcome=end.substr(raw.size()+1,at-raw.size()-1);
    c.disconnected=outcome.compare(0,14,"disconnected (")==0;
    if(!c.disconnected&&outcome!="logged off normally"&&outcome!="used Quick Logoff")return false;
    for(size_t i=rev.size()-2;i>d+2;){
        const auto& a=rev[--i];
        if(registration(a)) c.registered=true;
        if(a=="ANSI Color Graphics Selected.") c.original=c.last="ANSI";
        if(a=="ASCII Text Selected.") c.original=c.last="ASCII";
        if(a.compare(0,19,"Graphics selected: ")==0&&a.size()>20){
            auto g=a.substr(19,a.size()-20);
            if(gfx(g))c.original=c.last=g;
        }
        if(a.compare(0,18,"Graphics changed: ")==0){
            auto to=a.find(" to ",18);
            if(to!=string::npos){
                auto g=a.substr(to+4,a.find(" at ",to+4)-to-4);
                if(gfx(g))c.last=g;
            }
        }
    }
    return true;
}


static fs::path log_path(const fs::path& root){
#ifdef _WIN32
    return root/"Logs"/"CALLERS.LOG";
#else
    return root/"logs"/"callers.log";
#endif
}
static bool archive(string s){
    s=lower(s);
    if(s.size()!=64||s.substr(0,8)!="callers-"||s.substr(60)!=".log"||s[27]!='-')return false;
    for(size_t i=8;i<27;++i){
        if(i==16?s[i]!='t':i==26?s[i]!='z':s[i]<'0'||s[i]>'9')return false;
    }
    return s.substr(28,32).find_first_not_of("0123456789abcdef")==string::npos;
}
class LogFile{
#ifdef _WIN32
    HANDLE file;
#else
    int file;
#endif
public:
    explicit LogFile(const fs::path& path){
        check(fs::is_regular_file(path)&&!fs::is_symlink(path),"Expected a regular caller log");
#ifdef _WIN32
        file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        check(file!=INVALID_HANDLE_VALUE,"Cannot read "+path.u8string());
#else
        file=open(path.c_str(),O_RDONLY|O_NOFOLLOW);
        check(file>=0,"Cannot read "+path.u8string());
#endif
    }
    LogFile(const LogFile&)=delete;
    ~LogFile(){
#ifdef _WIN32
        CloseHandle(file);
#else
        close(file);
#endif
    }
    std::int64_t length(){
#ifdef _WIN32
        LARGE_INTEGER n{};
        check(GetFileSizeEx(file,&n)!=0,"Cannot size caller log");
        return n.QuadPart;
#else
        return lseek(file,0,SEEK_END);
#endif
    }
    void read(std::int64_t pos,char* block,int n){
#ifdef _WIN32
        LARGE_INTEGER p{}; p.QuadPart=pos;
        DWORD got=0;
        bool ok=SetFilePointerEx(file,p,nullptr,FILE_BEGIN)&&ReadFile(file,block,n,&got,nullptr)&&got==DWORD(n);
#else
        bool ok=pread(file,block,n,pos)==n;
#endif
        check(ok,"Caller log changed or could not be read");
    }
};
static vector<Call> collect(const Config& cfg,const fs::path& dir){
    auto path=log_path(cfg.root);
    if(cfg.root.empty()){
        path=log_path(dir.parent_path().parent_path());
        if(!fs::is_regular_file(path))path=log_path(fs::current_path());
    }
    check(fs::is_regular_file(path),"Cannot find the SFX caller log. Set SFXPath in lastcall.cfg");
    vector<Call> calls;
    std::set<string> seen;
    bool valid=false;
    auto full=[&](){return int(calls.size())>=cfg.count;};
    auto scan=[&](const fs::path& input){
        LogFile file(input);
        auto end=file.length();
        check(end>=0,"Cannot size caller log");
        // Ignore an unfinished append. Only a closing --- opens a record
        // for reverse scanning. Skip activity text that is never displayed.
        bool complete=false;
        vector<string> fields;
        string line;
        std::array<char,65536> block{};
        while(end>0&&!full()){
            int n=int(std::min<std::int64_t>(end,block.size()));
            end-=n;
            file.read(end,block.data(),n);
            for(int i=n-1;i>=0&&!full();--i){
                char ch=block[i];
                if(ch!='\n'){
                    if(line.size()<4096)line+=ch;
                    continue;
                }
                std::reverse(line.begin(),line.end());
                if(!line.empty()&&line.back()=='\r')line.pop_back();
                if(line=="---"){complete=true;fields.clear();}
                else if(complete&&!line.empty()){
                    bool header=line.compare(0,8,"CALLER #")==0;
                    if(header||registration(line)||line.find(" called at ")!=string::npos||line.compare(0,9,"Graphics ")==0||
                       line=="ANSI Color Graphics Selected."||line=="ASCII Text Selected."||
                       line.compare(0,8,"SESSION ")==0||line.compare(0,10,"Duration: ")==0||
                       line.find(" logged off normally at ")!=string::npos||line.find(" used Quick Logoff at ")!=string::npos||
                       line.find(" disconnected (")!=string::npos){
                        fields.push_back(line);
                    }
                    if(header){
                        Call c;
                        if(parse(fields,c)){
                            valid=true;
                            auto key=lower(c.alias);
                            if((!c.disconnected||cfg.disconnects)&&c.seconds>=uint64_t(cfg.minsecs)&&
                               !cfg.excluded.count(key)&&(!cfg.unique||seen.insert(key).second))
                                calls.push_back(std::move(c));
                        }
                        complete=false;
                    }
                    if(fields.size()>1035)complete=false;
                }
                line.clear();
            }
        }
    };
    scan(path);
    if(!full()){
        vector<fs::path> older;
        for(auto& f:fs::directory_iterator(path.parent_path()))
            if(archive(f.path().filename().u8string())&&f.is_regular_file()&&!f.is_symlink())older.push_back(f.path());
        std::sort(older.rbegin(),older.rend());
        for(auto& old:older){scan(old);if(full())break;}
    }
    check(valid,"No complete SFX calls found. Existing output left in place.");
    return calls;
}
static string show_time(const string& s,bool h12){
    if(!h12)return s.substr(0,5);
    int h=number(s.substr(0,2));
    return std::to_string(100+(h+11)%12+1).substr(1)+s.substr(2,3)+(h>=12?"pm":"am");
}
static string show_date(const string& s,const string& fmt){
    auto m=s.substr(0,2),d=s.substr(3,2),y=s.substr(6,2);
    if(fmt=="dd/mm/yy")return d+"/"+m+"/"+y;
    if(fmt=="yy/mm/dd")return y+"/"+m+"/"+d;
    return m+"/"+d+"/"+y;
}
static string show_alias(const string& alias,int width){
    string text;
    for(unsigned char c:alias){
        if(int(text.size())==width)break;
        if(c>=32&&c<=126)text+=char(c);
        else if((c&0xc0)!=0x80)text+='?';
    }
    return text;
}
static string ink(int color){
    static const int ansi[]={30,34,32,36,31,35,33,37};
    return string("\x1b[0;")+(color>=8?"1;":"")+std::to_string(ansi[color%8])+";40m";
}
static string render(const Config& cfg,const vector<Call>& calls){
    auto art=read_file(cfg.art);
    auto eof=art.find('\x1a');
    if(eof!=string::npos)art.resize(eof);
    check(!art.empty()&&art.find('\0')==string::npos,"Invalid ANSI template");
    // Write a normal sequential ANSI file so simple BBS pagers need no
    // random-access cursor support. Reserve whole lines for the caller table.
    vector<string> rows;
    std::istringstream input(art);
    for(string line;std::getline(input,line);){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        rows.push_back(line);
    }
    while(!rows.empty()&&rows.back().empty())rows.pop_back();
    check(!rows.empty()&&rows.size()<=24,"Use a line-based ANSI template up to 24 lines");
    rows.resize(std::max(rows.size(),size_t(cfg.row+cfg.count-1)));
    for(int r=0;r<cfg.count;++r){
        auto& dest=rows[cfg.row+r-1];
        check(trim(dest).empty(),"Template must have blank lines for the configured caller rows");
        dest.clear();
        if(r>=int(calls.size()))continue;
        const auto& c=calls[r];
        auto mins=c.seconds/60;
        string dur=mins?std::to_string(mins):"<1";
        const int avail=cfg.columns[5]-cfg.columns[4]-1;
        if(int(dur.size())>avail)dur=string(avail-1,'9')+"+";
        if(dur.size()<3)dur=string(3-dur.size(),' ')+dur;
        string cells[]={show_alias(c.alias,cfg.alias_width),show_date(c.date,cfg.date),show_time(c.on,cfg.h12),
                        show_time(c.off,cfg.h12),dur,cfg.final_gfx?c.last:c.original,c.mode,c.node};
        const bool marked=cfg.mark_new&&c.registered;
        if(marked) cells[0]="* "+cells[0];
        int previous_color=-1;
        size_t cursor=1;
        for(int i=0;i<8;++i){
            const int color=i?cfg.colors[i]:cfg.palette[r%cfg.palette.size()];
            const size_t column=cfg.columns[i]-(i==0&&marked?2:0);
            dest+=string(column-cursor,' ');
            if(color!=previous_color) dest+=ink(color);
            dest+=cells[i];
            previous_color=color;
            cursor=column+cells[i].size();
        }
        dest+="\x1b[0m";
    }
    string out="\x1b[0m\x1b[2J\x1b[H";
    for(auto& line:rows)out+=line+"\r\n";
    return out+"\x1b[0m";
}
// SFX checks the bulletin's modification time. Compare the rendered bytes
// before creating a temporary file, even when the log or settings changed.
static bool matches_output(const fs::path& target,const string& data){
    if(!fs::exists(target)||fs::file_size(target)!=data.size())return false;
    std::ifstream file(target,std::ios::binary);
    check(file.good(),"Cannot compare existing bulletin "+target.u8string());
    string current(data.size(),'\0');
    file.read(current.data(),static_cast<std::streamsize>(current.size()));
    check(file.good(),"Cannot read existing bulletin "+target.u8string());
    return current==data;
}
static void publish(const fs::path& target,const string& data){
    auto tmp=target;
#ifdef _WIN32
    tmp+=L".tmp-"+std::to_wstring(GetCurrentProcessId());
    auto file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    check(file!=INVALID_HANDLE_VALUE,"Cannot create temporary output next to "+target.u8string());
    DWORD bytes=0;
    bool ok=WriteFile(file,data.data(),DWORD(data.size()),&bytes,nullptr)&&bytes==data.size()&&FlushFileBuffers(file);
    ok=CloseHandle(file)&&ok;
    if(!ok||!MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(tmp.c_str());throw runtime_error("Cannot publish "+target.u8string());
    }
#else
    tmp+=".tmp-"+std::to_string(getpid());
    int fd=open(tmp.c_str(),O_WRONLY|O_CREAT|O_EXCL,0644);
    check(fd>=0,"Cannot create temporary output next to "+target.u8string());
    bool ok=write(fd,data.data(),data.size())==ssize_t(data.size())&&fsync(fd)==0;
    ok=close(fd)==0&&ok;
    if(!ok||rename(tmp.c_str(),target.c_str())!=0){
        unlink(tmp.c_str());throw runtime_error("Cannot publish "+target.u8string());
    }
#endif
}
int main(){
    try{
        auto dir=folder();
        Config cfg(dir);
        auto calls=collect(cfg,dir);
        const auto data=render(cfg,calls);
        const bool unchanged=matches_output(cfg.out,data);
        if(!unchanged)publish(cfg.out,data);
        std::cout<<"Last Call 1.2b - "<<(unchanged?"unchanged ":"wrote ")
                 <<calls.size()<<" row(s) "<<(unchanged?"in ":"to ")<<cfg.out.u8string()<<"\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"Last Call: "<<e.what()<<"\n";return 1;}
}
