#pragma once
#include <algorithm>
#include <array>
#include <vector>
#include <limits>

namespace ember {
// Temporary broad phase for a single simulation step. Insert expanded bounds
// in reverse index order so a point query preserves the solver's exact order.
template<int WorldSize>
class CollisionGrid {
 static constexpr int Width=6, Side=(WorldSize+Width-1)/Width;
 struct Link {int index,next;};
 std::array<int,Side*Side> head;
 std::vector<Link> links;
 static int cell(float x){return std::clamp(int(x/Width),0,Side-1);}
public:
 explicit CollisionGrid(int reserve=0){head.fill(-1);links.reserve(reserve);}
 void clear(){head.fill(-1);links.clear();}
 static bool sameCell(float x,float y,float nx,float ny){
  return cell(x)==cell(nx)&&cell(y)==cell(ny);
 }
 static bool sameBounds(float x,float y,float nx,float ny,float reach){
  return sameCell(x-reach,y-reach,nx-reach,ny-reach)&&sameCell(x+reach,y+reach,nx+reach,ny+reach);
 }
 void insert(int index,float x,float y,float reach){
  const int left=cell(x-reach),right=cell(x+reach),bottom=cell(y+reach);
  for(int row=cell(y-reach);row<=bottom;row++)for(int col=left;col<=right;col++){
   int& first=head[row*Side+col];
   links.push_back({index,first});first=int(links.size())-1;
  }
 }
 struct Cursor {
  const Link* links=nullptr;
  int link=-1;
  // A collision can move the query (or another body) across a cell boundary.
  // Resume the ordered reference scan for the remainder of that query.
  int next(int from,bool moved=false){
   if(!links||moved)return from;
   while(link>=0&&links[link].index<from)link=links[link].next;
   if(link<0)return std::numeric_limits<int>::max();
   const int i=links[link].index;link=links[link].next;return i;
  }
 };
 Cursor at(float x,float y)const{return {links.data(),head[cell(y)*Side+cell(x)]};}
};
}
