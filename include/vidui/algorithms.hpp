#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>
#include <cstdint>
#include <limits>
#include <utility>
namespace vidui {
struct Range { size_t begin{}, end{}; };
inline Range visible_rows(size_t count, double offset, double height,double row_height,size_t overscan=2) noexcept {
    if (!std::isfinite(offset)||!std::isfinite(height)||!std::isfinite(row_height)||row_height<=0||height<=0) return {};
    offset=std::max(0.0,offset);
    const auto clamp_index=[&](double value){return value>=static_cast<double>(count)?count:static_cast<size_t>(std::max(0.0,value));};
    size_t a=clamp_index(std::floor(offset/row_height)),b=clamp_index(std::ceil((offset+height)/row_height));
    return {a>overscan?a-overscan:0,b+std::min(overscan,count-b)};
}
struct Interval { int64_t first,last; uint32_t id; };
/* Immutable sorted interval index with subtree maximal end, built O(n log n).
   Query intersects [first,last); call rebuild when model changes. */
class IntervalIndex {
    std::vector<Interval> data_; std::vector<int64_t> maxima_;
    int64_t build(size_t n,size_t l,size_t r) {
        if(r-l==1)return maxima_[n]=data_[l].last;
        auto m=l+(r-l)/2;
        return maxima_[n]=std::max(build(n*2,l,m),build(n*2+1,m,r));
    }
    void query_impl(size_t n,size_t l,size_t r,int64_t a,int64_t b,std::vector<uint32_t>& o) const {
        if(maxima_[n]<=a||data_[l].first>=b)return;
        if(r-l==1){if(data_[l].last>a&&data_[l].first<b)o.push_back(data_[l].id);return;}
        auto m=l+(r-l)/2;query_impl(n*2,l,m,a,b,o);query_impl(n*2+1,m,r,a,b,o);
    }
public:
    void rebuild(std::vector<Interval> v){
        std::erase_if(v,[](auto x){return x.first>=x.last;});
        std::sort(v.begin(),v.end(),[](auto a,auto b){return a.first<b.first;});
        data_=std::move(v);maxima_.assign(data_.empty()?0:data_.size()*4,std::numeric_limits<int64_t>::min());
        if(!data_.empty())build(1,0,data_.size());
    }
    void query(int64_t a,int64_t b,std::vector<uint32_t>& out) const {out.clear();if(a<b&&!data_.empty())query_impl(1,0,data_.size(),a,b,out);}
};
inline float ease(float t) noexcept {t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
}
