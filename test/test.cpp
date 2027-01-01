#include "TestData.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <regex>
int main(){
 auto p=testProject();int bad=0,n=0;
 std::ifstream f("test/expected.json");std::stringstream ss;ss<<f.rdbuf();std::string s=ss.str();
 std::regex re("\"(\\d+)\":\\[(-?\\d+),\"(\\w+)\",\"([^\"]*)\"\\]");
 auto t=dc::buildTable(p,"ez","ggd",{});
 for(std::sregex_iterator it(s.begin(),s.end(),re),e;it!=e;++it){int in=std::stoi((*it)[1]),out=std::stoi((*it)[2]);std::string how=(*it)[3],to=(*it)[4];n++;
  auto&r=t[in];if(r.out!=out||how!=dc::howName(r.how)||to!=r.playsAs){bad++;printf("MISMATCH in %d: js %d %s %s | c++ %d %s %s\n",in,out,how.c_str(),to.c_str(),r.out,dc::howName(r.how),r.playsAs.c_str());}}
 printf("EZ->GGD: %d notes compared, %d mismatches\n",n,bad);
 // thousands of made-up kits, with the app's answer for each sound
 auto split=[](const std::string&x){std::vector<std::string>v;std::istringstream i(x);std::string w;while(i>>w)v.push_back(w);return v;};
 std::ifstream mc("test/merge-cases.txt");std::string line;int kits=0,sounds=0,wrong=0;
 while(std::getline(mc,line)){auto a=line.find('|'),b=line.rfind('|');auto src=split(line.substr(0,a)),has=split(line.substr(a+1,b-a-1)),want=split(line.substr(b+1));kits++;
  auto plan=dc::mergePlan(p,{src.begin(),src.end()},{has.begin(),has.end()});
  for(size_t i=0;i<src.size();i++){sounds++;auto got=plan[src[i]].to;if(got.empty())got="-";if(got!=want[i]&&wrong++<10)printf("MISMATCH %s: js %s | c++ %s\n  kit: %s\n",src[i].c_str(),want[i].c_str(),got.c_str(),line.substr(a+1,b-a-1).c_str());}}
 printf("Made-up kits: %d pairs, %d sounds compared, %d mismatches\n",kits,sounds,wrong);bad+=wrong+(kits==0);
 // group routing: cymbals to GGD (channel 2), everything else stays on EZ (channel 1)
 auto g=dc::buildTable(p,"ez","ez",{{"Cymbals","ggd"}});
 int ch[2]={0,0};for(auto&r:g)if(r.out>=0)ch[r.channel]++;
 printf("Split: %d notes on ch1 (EZ), %d on ch2 (GGD)\n",ch[0],ch[1]);
 printf("  kick 36 -> %d ch%d, crash-2 49 -> %d ch%d, ride bow 51 -> %d ch%d, ride choke 54 -> %d (%s)\n",g[36].out,g[36].channel+1,g[49].out,g[49].channel+1,g[51].out,g[51].channel+1,g[54].out,dc::howName(g[54].how));
 // channels: the first 16 kits keep their position, later ones take a free one
 dc::Project many;for(int i=0;i<30;i++)many.kits.push_back({"k"+std::to_string(i),"","",{}});
 auto c=dc::kitChannels(many,"k20",{{"A","k1"},{"B","k25"},{"C","k0"},{"D","k20"}});
 bool okc=c.size()==4&&c["k0"]==0&&c["k1"]==1&&c["k20"]==2&&c["k25"]==3&&dc::kitChannels(many,"k20",{})["k20"]==0;
 printf("Channels for long kit lists: %s\n",okc?"ok":"WRONG");if(!okc)bad++;
 return bad?1:0;}
