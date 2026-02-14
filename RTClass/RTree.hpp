//
//  Rtree.hpp
//  RTClass
//
//  Created by Chris Eborn on 12/02/2026.
//

#ifndef RTree_hpp
#define RTree_hpp

#include <stdio.h>
#include <math.h>
#include <assert.h>
#include <stdlib.h>
#include <vector>

//#define CONVERTER

class RTFileStream;

bool LoadHeader(const char* a_fileName, int& MaxNodes);
bool LoadHeader(RTFileStream& a_stream, int& MaxNodes);

class RTree {
    
public:
    
    struct Node;
    struct Branch;
    
    struct Rect
    {
        double m_min[2];
        double m_max[2];
    };
    
    struct Node
    {
        bool IsInternalNode()                         { return (m_level > 0); } // Not a leaf, but a internal node
        bool IsLeaf()                                 { return (m_level == 0); } // A leaf, contains data
        int m_count;                                  ///< Count
        int m_level;                                  ///< Leaf is zero, others positive
        int m_id;
        int parent_id;
        Branch* m_branch;
    };
    
    RTree(int Max,int Min);
  
    bool Load(const char* a_fileName);
    bool Load(RTFileStream& a_stream);
    int SearchBuffer(const double a_min[2], const double a_max[2], int* buffer, int max) const;
    bool SearchBuffer(RTree::Node* a_node, RTree::Rect* a_rect, int& a_foundCount, int* buffer, int max) const;
    size_t NNSearchFirst(const double a_min[2], const double a_max[2], int* idval, double* dist) const;
    size_t NNSearchBuffer(const double a_min[2], const double a_max[2], int* idbuffer, double* dbuffer ,int max) const;
    
    double SquareDistance(Rect const& a_rectA, Rect const& a_rectB) const;
    void RemoveAll();
    void RemoveAllRec(Node* a_node);
    std::vector<typename RTree::Rect> ListTree() const;
    bool Overlap(RTree::Rect* a_rectA, RTree::Rect* a_rectB) const;
    
    Node* m_root;
    

#ifdef CONVERTER
    
    struct RectID
    {
        double m_min[2];
        double m_max[2];
        int id;
        int data;
    };
    
    void SetRoot(int id, int level);
    void SetNode(int id, int parent_id,const double a_min[2], const double a_max[2]);
    void SetLeaf(int id, int parent_id, const double a_min[2], const double a_max[2], const int& a_dataId);
    Node* GetNode(int id);
    bool Save(const char* a_fileName);
    bool Save(RTFileStream& a_stream);
    bool SaveRec(Node* a_node, RTFileStream& a_stream);
    std::vector<typename RTree::RectID> ListTreeID() const;
    
#endif
    
    
};



//}
#endif // !RTree_hpp
