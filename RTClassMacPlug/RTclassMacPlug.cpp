//
//  RTclassMacPlug.cpp
//  RTClass
//
//  Created by Chris Eborn on 12/02/2026.
//

#include "RTclassMacPlug.hpp"

#include <iostream>
#include <fstream>

#ifdef UNITY_LOGGING_XX
#include "IUnityInterface.h"
#include "IUnityLog.h"
#endif

#if _MSC_VER // this is defined when compiling with Visual Studio
#define EXPORT_API __declspec(dllexport) // Visual Studio needs annotating exported functions with this
#else
#define EXPORT_API // XCode does not need annotating exported functions
#endif

extern "C"
{

#ifdef UNITY_LOGGING_XX
static IUnityLog* s_UnityLog = NULL;
char logstring[256];
#endif

RTree* Load(const char* a_fileName);

EXPORT_API void LoadMap(const char* path, int tree_num)
{
    if ((path != NULL) && (path[0] != '\0')) {
        trees[tree_num]=Load(path);
    }
#ifdef UNITY_LOGGING_XX
    snprintf(logstring, 256, "Load %s to %d",path,tree_num);
    UNITY_LOG(s_UnityLog, logstring);
#endif
    //
    //std::vector<RTree::RectID> tl = trees[tree_num]->ListTreeID();
   
    //for(RTree::RectID entry : tl)
    //{
    //    snprintf(logstring, 256, "id=%d",entry.data);
    //    UNITY_LOG(s_UnityLog, logstring);
  // }
}

EXPORT_API  void  DoSearchIn(int treenum,int* rdata, int rcount, int* ocount, double minX, double minY, double maxX, double maxY)
{
    double min[2];
    double max[2];
    min[0] = minX;
    min[1] = minY;
    max[0] = maxX;
    max[1] = maxY;
    
    if (trees[treenum]==NULL)
    {
        *ocount=-1;
        return;
    }
    *ocount = trees[treenum]->SearchBuffer(min, max, rdata, rcount);
}

EXPORT_API  void  DoNNSearchIn(int treenum,int* rdata, double* doubledata,int rcount, int* ocount, double minX, double minY, double maxX, double maxY)
{
    double min[2];
    double max[2];
    min[0] = minX;
    min[1] = minY;
    max[0] = maxX;
    max[1] = maxY;

    *ocount  = trees[treenum]->NNSearchBuffer(min, max, rdata, doubledata, rcount);
}

EXPORT_API  void  NNSearchFirst(int treenum, int* rdata, double* distdata, int* ocount,double minX, double minY, double maxX, double maxY)
{
    double min[2];
    double max[2];
    min[0] = minX;
    min[1] = minY;
    max[0] = maxX;
    max[1] = maxY;

    *ocount  = trees[treenum]->NNSearchFirst(min, max, rdata, distdata);
}

RTree* Load(const char* a_fileName)
{
    int MaxNodes=0;
 
    LoadHeader(a_fileName, MaxNodes);

    RTree* t = new RTree(MaxNodes,2);
    
    t->Load(a_fileName);
    
    
    return t;
}


#ifdef UNITY_LOGGING_XX

extern "C" void UNITY_INTERFACE_EXPORT UNITY_INTERFACE_API UnityPluginLoad(IUnityInterfaces* unityInterfacesPtr)
{
    s_UnityLog = unityInterfacesPtr->Get<IUnityLog>();
    snprintf(logstring, 256, "Loaded rtree plugin");
    UNITY_LOG(s_UnityLog, logstring);
}

extern "C" void UNITY_INTERFACE_EXPORT UNITY_INTERFACE_API UnityPluginUnload()
{
    snprintf(logstring, 256, "UnLoading tree plugin");
    UNITY_LOG(s_UnityLog, logstring);
    s_UnityLog = nullptr;
}
#endif

}

