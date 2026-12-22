#include "sample_host/page_file.h"
#include <iostream>
#include <iterator>
#include <cassert>
int main(){
 std::string s(std::istreambuf_iterator<char>(std::cin),{}),why;
 sample_host::PageFile f;
 if(!sample_host::read_page_file(s,f,why)){std::cerr<<why;return 1;}
 std::cout<<f.vst2<<" "<<f.pages.size()<<" pages, skins "<<f.skin.pages.size()<<" "<<why<<std::endl;
 assert(f.pages.size()==17&&f.skin.pages.size()==17&&f.vst2=="IkS1");
 for(auto&p:f.pages)assert(p.params.size()==3);
}
