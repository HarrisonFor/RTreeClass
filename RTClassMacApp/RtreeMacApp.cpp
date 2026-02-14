//
//  RtreeMacApp.cpp
//  RTClassMacApp
//
//  Created by Chris Eborn on 12/02/2026.
//

// Ive added a preprocessor macro to the xcode scheme for this as well

#include "RtreeMacApp.hpp"
#include <iostream>
#include <fstream>
#ifdef CONVERTER
#include "json.h"
#endif

int* buffer = new int[128];

RTree* Load(const char* a_fileName);
void LoadMapConfig(std::string MapConfigJsonPath);
void ConvertRtree(std::string JSONPath, int MaxN,std::string DatPath,std::string DatJPath);
int ReadJSonString(Json::Value& root,std::string path);
std::vector<Json::Value> GetAtHeight(Json::Value js, int height);
void SetEm(RTree* t,std::vector<Json::Value> r, int h);

int main(int argc, const char * argv[]) {
    LoadMapConfig("/Users/chriseborn/Downloads/MapConfig2.json");
    //return 0;
   // RTree* t1=Load("/Users/chriseborn/Downloads/Low.dat");
    // RTree* t2=Load("/Users/chriseborn/Downloads/Bang.dat");
    // std::vector<RTree::RectID> tl = t2->ListTreeID();
    
    //for(RTree::RectID entry : tl)
   // {
       // std::cout << "Entry:  " << entry.data << std::endl;
    //    std::cout << "Found Entry:  " << entry.data << std::endl;
   // }
    //std::vector<typename RTree::RectID> RTree::ListTreeID() const
    //LoadMapConfig("/Users/chriseborn/Downloads/MapConfig2.json");
}

RTree* Load(const char* a_fileName)
{
    int MaxNodes=0;
    LoadHeader(a_fileName, MaxNodes);
   
    RTree* t = new RTree(MaxNodes,2);
    
    t->Load(a_fileName);
    
    double a_min[2];
    double a_max[2];
    int max=100;
    int nhits;

    a_min[0]=0;
    a_min[1]=0;
    a_max[0]=180;
    a_max[1]=180;
    
    nhits=t->SearchBuffer(a_min, a_max ,buffer,max );
    
    //std::cout << "hits = " << nhits << std::endl;
    
    return t;
}

void LoadMapConfig(std::string MapConfigJsonPath)
{
    Json::Value ConfigRoot;
    ReadJSonString(ConfigRoot,MapConfigJsonPath);

    int CityMax=ConfigRoot["mMaxNodesCity"].asInt();
    std::string CityJPath = ConfigRoot["mCityMapsJSONPath"].asString();
    std::string CityDPath = ConfigRoot["mCityMapsDatPath"].asString();
    std::string CityDJPath = ConfigRoot["mCityMapsDatJsonPath"].asString();
    std::cout << "Cities JSON is" << ConfigRoot << std::endl;
    std::cout << "Cities JSON is" << CityJPath << std::endl;
    ConvertRtree( CityJPath, CityMax,CityDPath, CityDJPath);
    
    int CityShareMax=ConfigRoot["mMaxNodesCityShared"].asInt();
    std::string CityShareJPath = ConfigRoot["mSharedCityMapsJSONPath"].asString();
    std::string CityShareDPath = ConfigRoot["mSharedCityMapsDatPath"].asString();
    std::string CityShareDJPath = ConfigRoot["mSharedCityMapsDatJsonPath"].asString();
    std::cout << "Convert" << CityJPath << " -> " << CityShareDPath << std::endl;
    ConvertRtree( CityShareJPath, CityShareMax,CityShareDPath,CityShareDJPath);
    
    int LowMax=ConfigRoot["mMaxNodesLow"].asInt();
    std::string LowJPath = ConfigRoot["mLowMapsJSONPath"].asString();
    std::string LowDPath = ConfigRoot["mLowMapsDatPath"].asString();
    std::string LowDJPath = ConfigRoot["mLowMapsDatJsonPath"].asString();
    std::cout << "Convert" << LowJPath<< " -> " << LowDPath << std::endl;
    ConvertRtree(  LowJPath, LowMax,LowDPath,LowDJPath);

}

//Dat apath is actually a name - write to tmp
void ConvertRtree(std::string JSONPath, int MaxN,std::string DatPath,std::string DatJPath)
{
    RTree* Tree =  new RTree(MaxN,2);
    
    Json::Value root;
    int rcount;
    ReadJSonString(root,JSONPath);

    auto NodeArray = root["serializedNodes"];
    auto rootNode = NodeArray[0];
    int root_height = rootNode["Height"].asInt();
    int root_count = rootNode["childCount"].asInt();
    int root_id = rootNode["id"].asInt();

    Tree->RemoveAll();
    Tree->SetRoot(root_id, root_height-1);
    
    int current_height = root_height;
    current_height=current_height-1;
    
    while (current_height > 0) {
         
            std::vector<Json::Value> r = GetAtHeight(NodeArray, current_height);
            rcount=r.size();
            if (rcount==0)
            {
                std::cout << "rcount was zero! " << current_height << std::endl;
                break;
            }
            else
            {
                std::cout << "rcount=" << rcount << std::endl;
            }
    
            SetEm(Tree,r, current_height);
            current_height--;
    }
    
    std::vector<Json::Value> rn = GetAtHeight(NodeArray, 0);
    
    std::cout << "set leaves" << std::endl;
    
    for (auto ri : rn)
    {
        int id = ri["id"].asInt();
        int iData = ri["DataInt"].asInt();

        if (iData < 0)
        {
            std::cout << id << " Must be positive!!!! " << iData << std::endl;
            return;
        }

        int parent_id = ri["parent_id"].asInt();
        double min0 = ri["Data"]["MinX"].asDouble();
        double min1 = ri["Data"]["MinY"].asDouble();
        double max0 = ri["Data"]["MaxX"].asDouble();
        double max1 = ri["Data"]["MaxY"].asDouble();
        double min[] = { min0,min1 };
        double max[] = { max0,max1 };
        //std::cout << id << "  id=" << iData << std::endl;
      
        Tree->SetLeaf(id, parent_id, min, max,iData);
    }
    
    std::cout <<  " Saving to " << DatPath.c_str() << std::endl;
    std::string op = "/Users/chriseborn/Downloads/" + DatPath;
    Tree->Save(op.c_str());
   //Tree->Save(DatPath.c_str());
   // Tree->ListTree(DatJPath);
}
     
void SetEm(RTree* tree,std::vector<Json::Value> r, int h)
{
    for (auto ri : r)
    {
        int id = ri["id"].asInt();
        int count = ri["childCount"].asInt();
        int parent_id = ri["parent_id"].asInt();
       
        double min0 = ri["Data"]["MinX"].asDouble();
        double min1 = ri["Data"]["MinY"].asDouble();
        double max0 = ri["Data"]["MaxX"].asDouble();
        double max1 = ri["Data"]["MaxY"].asDouble();
        double min[] = { min0,min1 };
        double max[] = { max0,max1 };
        tree->SetNode(id, parent_id,min,max);
        std::cout << "Main: Done tree set node " << min[0] << " " << min[1] << std::endl;
        std::cout << "Main: Done tree set height " << h << std::endl;
        std::cout  << std::endl;
    }
}


int ReadJSonString(Json::Value& root,std::string path)
{
    std::ifstream ifs;
    ifs.open(path);
    Json::CharReaderBuilder builder;
    JSONCPP_STRING errs;
    if (!parseFromStream(builder, ifs, &root, &errs)) {
        std::cout << errs << std::endl;
        return EXIT_FAILURE;
    }
    ifs.close();
    return EXIT_SUCCESS;
}

std::vector<Json::Value> GetAtHeight(Json::Value js, int height)
{
    std::vector<Json::Value> result;

    for (auto it : js)
    {
        if (it["Height"] == height)
        {
            result.push_back(it);
        }
        
    }
    return result;
}
