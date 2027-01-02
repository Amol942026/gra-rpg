#pragma once
#include <string>
#include <string_view>

namespace ember {
inline constexpr char DefaultHeroName[]="Wędrowiec";
inline constexpr int HeroNameMin=3,HeroNameMax=15;

// This alphabet has only one- and two-byte UTF-8 letters. Match whole code
// points, including when reading an untrusted name from a save or clipboard.
inline int heroNameLength(std::string_view s){
 int count=0;
 while(!s.empty()){
  unsigned char ch=s.front();
  if((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z'))s.remove_prefix(1);
  else if((ch==0xc3||ch==0xc4||ch==0xc5)&&s.size()>=2&&
          std::string_view("ąćęłńóśźżĄĆĘŁŃÓŚŹŻ").find(s.substr(0,2))!=std::string_view::npos)s.remove_prefix(2);
  else return -1;
  ++count;
 }
 return count;
}
inline bool validHeroName(std::string_view name){
 const int n=heroNameLength(name);
 return n>=HeroNameMin&&n<=HeroNameMax;
}
inline std::string addressedTo(std::string line,const std::string& name){
 if(name!=DefaultHeroName){
  for(std::string_view word:{"Wędrowcze","wędrowcze","Wędrowiec"}){
   auto pos=line.find(word);
   if(pos==std::string::npos)continue;
   do {
    line.replace(pos,word.size(),name);
    pos=line.find(word,pos+name.size());
   }while(pos!=std::string::npos);
   break; // A line uses one grammatical form. Never scan the inserted name.
  }
 }
 return line;
}
}
