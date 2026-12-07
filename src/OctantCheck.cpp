#include "OctantCheck.h"
#include <sstream>

std::vector<std::string> checkFirstOctant(const Scene&s){
    std::vector<std::string> problems;
    for (std::size_t i=0;i<s.objects.size();++i){
        const Object& o=*s.objects[i];
        Vector3 mn,mx;
        std::ostringstream msg;
        msg<<"objeto "<<i<<" ("<<o.typeName()<<"): ";
        if (!o.bounds(mn,mx)){
            msg<<"ilimitado, nao cabe no primeiro octante";
            problems.push_back(msg.str());
        }else if (mn.x<=0.f||mn.y<=0.f||mn.z<=0.f){
            msg<<"canto minimo ("<<mn.x<<", "<<mn.y<<", "<<mn.z<<") tem coordenada <= 0";
            problems.push_back(msg.str());
        }
    }
    return problems;
}
