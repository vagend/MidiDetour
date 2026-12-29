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
 // group routing: cymbals to GGD (channel 2), everything else stays on EZ (channel 1)
 auto g=dc::buildTable(p,"ez","ez",{{"Cymbals","ggd"}});
 int ch[2]={0,0};for(auto&r:g)if(r.out>=0)ch[r.channel]++;
 printf("Split: %d notes on ch1 (EZ), %d on ch2 (GGD)\n",ch[0],ch[1]);
 printf("  kick 36 -> %d ch%d, crash-2 49 -> %d ch%d, ride bow 51 -> %d ch%d, ride choke 54 -> %d (%s)\n",g[36].out,g[36].channel+1,g[49].out,g[49].channel+1,g[51].out,g[51].channel+1,g[54].out,dc::howName(g[54].how));
 return bad;}
