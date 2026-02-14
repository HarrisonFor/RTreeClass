#include "RTree.hpp"
#include <iostream>
#include <filesystem>

class RTFileStream
{
    FILE* m_file;
    
public:
    
    
    RTFileStream()
    {
        m_file = NULL;
    }
    
    ~RTFileStream()
    {
        Close();
    }
    
    bool Open(const char* a_fileName, const char* mode)
    {
#if defined(_WIN32) && defined(__STDC_WANT_SECURE_LIB__)
        return fopen_s(&m_file, a_fileName, mode) == 0;
#else
        m_file = fopen(a_fileName, mode);
        // std::cout << "OpenRead " << a_fileName << "errno is::" << errno <<  std::endl;
        
        return m_file != nullptr;
#endif
    }
    
    bool OpenRead(const char* a_fileName)
    {
        //std::cout << "OpenRead " << a_fileName << std::endl;
        
        return this->Open(a_fileName, "rb");
    }
    
    void Close()
    {
        if(m_file)
        {
            fclose(m_file);
            m_file = NULL;
        }
    }
    
    template< typename TYPE >
    size_t Read(TYPE& a_value)
    {
        return fread((void*)&a_value, sizeof(a_value), 1, m_file);
    }
    
    template< typename TYPE >
    size_t ReadArray(TYPE* a_array, int a_count)
    {
        return fread((void*)a_array, sizeof(TYPE) * a_count, 1, m_file);
    }
    
#ifdef CONVERTER

    bool OpenWrite(const char* a_fileName)
    {
        return this->Open(a_fileName, "wb");
    }
    
    template< typename TYPE >
    size_t Write(const TYPE& a_value)
    {
      return fwrite((void*)&a_value, sizeof(a_value), 1, m_file);
    }
    
    template< typename TYPE >
    size_t WriteArray(const TYPE* a_array, int a_count)
    {
      return fwrite((void*)a_array, sizeof(TYPE) * a_count, 1, m_file);
    }

#endif
};


bool LoadHeader(const char* a_fileName, int& MaxNodes)
{
    RTFileStream stream;
    
    //std::cout << "2 LoadHeader "  <<  std::endl;
    int Max=0;
    
    if(!stream.OpenRead(a_fileName))
    {
        //std::cout << "LoadHeader cant find tree: "  << a_fileName << std::endl;
        return false;
    }
    bool result = LoadHeader(stream,Max);
    
    stream.Close();
    
    MaxNodes=Max;
    //std::cout << "tree max is : "  << Max << std::endl;
    return result;
};

bool LoadHeader(RTFileStream& a_stream,int& Max)
{
    int _dataFileId = ('R'<<0)|('T'<<8)|('R'<<16)|('E'<<24);
    int dataFileId = 0;
    int dataSize = 0;
    int dataNumDims = 0;
    int dataElemSize = 0;
    int dataElemRealSize = 0;
    int dataMaxNodes = 0;
    int dataMinNodes = 0;
    
    a_stream.Read(dataFileId);
    a_stream.Read(dataSize);
    a_stream.Read(dataNumDims);
    a_stream.Read(dataElemSize);
    a_stream.Read(dataElemRealSize);
    a_stream.Read(dataMaxNodes);
    a_stream.Read(dataMinNodes);
    
    bool result = true;
    Max=dataMaxNodes;
    
    //std::cout << "LoadHeader Stream has Max: "  << Max << std::endl;
    
    return result;
}
    
    
int MAXNODES;
int MINNODES;


struct RTree::Branch
{
    RTree::Rect m_rect;                                  ///< Bounds
    RTree::Node* m_child;                                ///< Child node
    int m_data;                              ///< Data Id
};


RTree::Node* AllocNode(int MaxNodes);
//public:

// RTree(const RTree& other);
// virtual ~RTree();

RTree::RTree(int MaxNodes,int MinNodes)
{
    MAXNODES = MaxNodes;
    MINNODES = MinNodes;
    m_root = AllocNode(MaxNodes);
    m_root->m_level = 0;
    std::cout << "Made tree " << MaxNodes << std::endl;
    for (int index = 0; index < MAXNODES; ++index)
    {
        RTree::Branch* curBranch = &m_root->m_branch[index];
        //std::cout << " curBranch index " << index << std::endl;
        curBranch->m_child = NULL;
    }
};

bool RTree::Load(const char* a_fileName)
{
    RTFileStream stream;
    RemoveAll();
    
    if(!stream.OpenRead(a_fileName))
    {
        //std::cout << "Load cant find tree: "  << a_fileName << std::endl;
        return false;
    }
    bool result = RTree::Load(stream);
    
    stream.Close();
    
    RTree::ListTree();
    
    return result;
};

int RTree::SearchBuffer(const double a_min[2], const double a_max[2], int* buffer, int max) const
{
    Rect rect;
    for (int axis = 0; axis < 2; ++axis)
    {
        rect.m_min[axis] = a_min[axis];
        rect.m_max[axis] = a_max[axis];
    }
    int foundCount = 0;
    
    SearchBuffer(m_root, &rect, foundCount, buffer,max);

    return foundCount;
}

bool RTree::SearchBuffer(RTree::Node* a_node, RTree::Rect* a_rect, int& a_foundCount, int* buffer, int max) const
{

    if (a_node->IsInternalNode())
    {
        // This is an internal node in the tree
        for (int index = 0; index < a_node->m_count; ++index)
        {
            if (Overlap(a_rect, &a_node->m_branch[index].m_rect))
            {
                if (!SearchBuffer(a_node->m_branch[index].m_child, a_rect, a_foundCount, buffer, max))
                {
                    // The callback indicated to stop searching
                    return false;
                }
            }
        }
    }
    else
    {
        // This is a leaf node
        for (int index = 0; index < a_node->m_count; ++index)
        {
            if (Overlap(a_rect, &a_node->m_branch[index].m_rect))
            {
                int& id = a_node->m_branch[index].m_data;
                buffer[a_foundCount] = id;

                ++a_foundCount;
                if (a_foundCount == max)
                {
                    return false;
                }
             

            }
        }
    }
    return true; // Continue searching
}


size_t RTree::NNSearchFirst(const double a_min[2], const double a_max[2], int* idval, double* dist) const
{
    Rect rect;
    for (int axis = 0; axis < 2; ++axis)
    {
        rect.m_min[axis] = a_min[axis];
        rect.m_max[axis] = a_max[axis];
    }

    struct QueueItem
    {
        QueueItem(Branch* branch, double distance) :
            branch(branch),
            distance(distance)
        {
        }
        // Sort in the queue with the minimum distance
        // taking priority
        bool operator<(QueueItem const& a) const
        {
            return this->distance > a.distance;
        }

        Branch* branch;
        double distance;
    };

    std::priority_queue<QueueItem> search_queue;

    // All branches in the root node are inserted into the priority queue.
    for (auto i = 0; i < m_root->m_count; ++i)
    {
        auto d = this->SquareDistance(rect, m_root->m_branch[i].m_rect);
        search_queue.emplace(m_root->m_branch + i, d);
    }

    size_t foundCount = 0;

    // Until the queue is empty
    while (!search_queue.empty())
    {
        // Process the top item in the queue
        auto process = std::move(search_queue.top());
        search_queue.pop();

        if (process.branch->m_child)
        {
            // If the branch has children, add them all into the queue
            Node* node = process.branch->m_child;

            for (auto i = 0; i < node->m_count; ++i)
            {
                auto d = this->SquareDistance(rect, node->m_branch[i].m_rect);
                search_queue.emplace(node->m_branch + i, d);
            }
        }
        else
        {
            // If this is a leaf, then we have found a minimum distance
            // Call the callback
            idval[0] = process.branch->m_data;
            dist[0] = process.distance;
            return 1;
        }
    }
    // No more items to search
    return foundCount;
}


size_t RTree::NNSearchBuffer(const double a_min[2], const double a_max[2], int* idbuffer, double* dbuffer ,int max) const
{
    // Create a search rectangle
    Rect rect;
    for (int axis = 0; axis < 2; ++axis)
    {
        rect.m_min[axis] = a_min[axis];
        rect.m_max[axis] = a_max[axis];
    }
    // class to store branches in the priority queue
    struct QueueItem
    {
        QueueItem(Branch* branch, double distance) :
            branch(branch),
            distance(distance)
        {
        }

        // Sort in the queue with the minimum distance
        // taking priority
        bool operator<(QueueItem const& a) const
        {
            return this->distance > a.distance;
        }

        Branch* branch;
        double distance;
    };

    std::priority_queue<QueueItem> search_queue;

    // All branches in the root node are inserted into the priority queue.
    for (auto i = 0; i < m_root->m_count; ++i)
    {
        auto d = this->SquareDistance(rect, m_root->m_branch[i].m_rect);
        search_queue.emplace(m_root->m_branch + i, d);
    }

    size_t foundCount = 0;

    // Until the queue is empty
    while (!search_queue.empty())
    {
        // Process the top item in the queue
        auto process = std::move(search_queue.top());
        search_queue.pop();

        if (process.branch->m_child)
        {
            // If the branch has children, add them all into the queue
            Node* node = process.branch->m_child;

            for (auto i = 0; i < node->m_count; ++i)
            {
                auto d = this->SquareDistance(rect, node->m_branch[i].m_rect);
                search_queue.emplace(node->m_branch + i, d);
            }
        }
        else
        {
            // If this is a leaf, then we have found a minimum distance
            // Call the callback
            idbuffer[foundCount] = process.branch->m_data;
            dbuffer[foundCount] = process.distance;
            ++foundCount;
            if (foundCount >= max)
            {
                return foundCount;
            }
        }
    }

    return foundCount;
}

double RTree::SquareDistance(Rect const& a_rectA, Rect const& a_rectB) const
{
    double dist{};

    for (int index = 0; index < 2; ++index)
    {
        auto diff1 = a_rectA.m_min[index] - a_rectB.m_max[index];
        auto diff2 = a_rectA.m_max[index] - a_rectB.m_min[index];

        dist += diff1 * diff2 < 0 ? 0 : std::min(diff1 * diff1, diff2 * diff2);
    }
    return dist;
}


bool LoadRec(RTree::Node* a_node, RTFileStream& a_stream)
{
    //std::cout << " LoadRec with MaxNodes " << MAXNODES << std::endl;
    
    for (int index = 0; index < MAXNODES; ++index)
    {
        RTree::Branch* curBranch = &a_node->m_branch[index];
        //std::cout << " curBranch index " << index << std::endl;
        curBranch->m_child = NULL;
    }
    
    a_stream.Read(a_node->m_level);
    a_stream.Read(a_node->m_count);
    
    if(a_node->IsInternalNode())  // not a leaf node
    {
        for(int index = 0; index < a_node->m_count; ++index)
        {
            RTree::Branch* curBranch = &a_node->m_branch[index];
            
            a_stream.ReadArray(curBranch->m_rect.m_min, 2);
            a_stream.ReadArray(curBranch->m_rect.m_max, 2);
            
            curBranch->m_child = AllocNode(MAXNODES);
            LoadRec(curBranch->m_child, a_stream);
        }
    }
    else // A leaf node
    {
        for(int index = 0; index < a_node->m_count; ++index)
        {
            RTree::Branch* curBranch = &a_node->m_branch[index];
            
            a_stream.ReadArray(curBranch->m_rect.m_min, 2);
            a_stream.ReadArray(curBranch->m_rect.m_max, 2);
            
            a_stream.Read(curBranch->m_data);
        }
    }
    
    return true; // Should do more error checking on I/O operations
}

bool RTree::Load(RTFileStream& a_stream)
{
    int _dataFileId = ('R'<<0)|('T'<<8)|('R'<<16)|('E'<<24);
    int _dataSize = sizeof(int);
    int _dataNumDims = 2;
    int _dataElemSize = sizeof(double);
    int _dataElemRealSize = sizeof(double);
    int _dataMaxNodes = MAXNODES;
    int _dataMinNodes = MINNODES;
    
    int dataFileId = 0;
    int dataSize = 0;
    int dataNumDims = 0;
    int dataElemSize = 0;
    int dataElemRealSize = 0;
    int dataMaxNodes = 0;
    int dataMinNodes = 0;
    
    a_stream.Read(dataFileId);
    a_stream.Read(dataSize);
    a_stream.Read(dataNumDims);
    a_stream.Read(dataElemSize);
    a_stream.Read(dataElemRealSize);
    a_stream.Read(dataMaxNodes);
    a_stream.Read(dataMinNodes);
    
    bool result = false;
    
    std::cout << " Load ::" << m_root->m_id << ":: " << std::endl;
    
    for (int index = 0; index < MAXNODES; ++index)
    {
        RTree::Branch* curBranch = &m_root->m_branch[index];
        //std::cout << " curBranch index " << index << std::endl;
        curBranch->m_child = NULL;
    }
    
    
    // Test if header was valid and compatible
    if(    (dataFileId == _dataFileId)
       && (dataSize == _dataSize)
       && (dataNumDims == _dataNumDims)
       && (dataElemSize == _dataElemSize)
       && (dataElemRealSize == _dataElemRealSize)
       && (dataMaxNodes == _dataMaxNodes)
       
       && (dataMinNodes == _dataMinNodes)
       )
    {
        // Recursively load tree
        result = LoadRec(m_root, a_stream);
    }
    
    return result;
}

RTree::Node* AllocNode(int MaxNodes)
{
    RTree::Node* newNode = new RTree::Node();
    newNode->m_count = 0;
    newNode->m_id = 2;
    newNode->m_level = -1;
    newNode->m_branch = new RTree::Branch[MaxNodes];
    return newNode;
}

void RTree::RemoveAll()
{
    RTree::RemoveAllRec(m_root);
   // m_root = new RTree::Node;
    m_root = AllocNode(MAXNODES);
    //m_root->m_count = 0;
    //m_root->m_level = 0;
}

void RTree::RemoveAllRec(Node* a_node)
{

  if(a_node->IsInternalNode()) // This is an internal node in the tree
  {
    for(int index=0; index < a_node->m_count; ++index)
    {
      RemoveAllRec(a_node->m_branch[index].m_child);
    }
  }
    delete a_node;
}

std::vector<typename RTree::Rect> RTree::ListTree() const
{

  std::vector<Rect> treeList;
  std::vector<Node*> toVisit;
    
  toVisit.push_back(m_root);

  while (!toVisit.empty()) {
    Node* a_node = toVisit.back();
    toVisit.pop_back();
    if(a_node->IsInternalNode())
    {
      // This is an internal node in the tree
      for(int index=0; index < a_node->m_count; ++index)
      {
        treeList.push_back(a_node->m_branch[index].m_rect);
        toVisit.push_back(a_node->m_branch[index].m_child);
      }
    }
    else
    {
      for(int index=0; index < a_node->m_count; ++index)
      {
        treeList.push_back(a_node->m_branch[index].m_rect);
        //std::cout << "Leaf::" << a_node->m_branch[index].m_data << " in " << a_node->m_id << std::endl;
      }
    }
  }
  return treeList;
}

bool RTree::Overlap(RTree::Rect* a_rectA, RTree::Rect* a_rectB) const
{
  for(int index=0; index <2; ++index)
  {
    if (a_rectA->m_min[index] > a_rectB->m_max[index] ||
        a_rectB->m_min[index] > a_rectA->m_max[index])
    {
      return false;
    }
  }
  return true;
}

#ifdef CONVERTER


bool RTree::Save(const char* a_fileName)
{
  RTFileStream stream;
  if(!stream.OpenWrite(a_fileName))
  {
    return false;
  }

  bool result = Save(stream);

  stream.Close();

  return result;
}

bool RTree::Save(RTFileStream& a_stream)
{
  // Write some kind of header
  int dataFileId = ('R'<<0)|('T'<<8)|('R'<<16)|('E'<<24);
  int dataSize = sizeof(int);
  int dataNumDims = 2;
  int dataElemSize = sizeof(double);
  int dataElemRealSize = sizeof(double);
  int dataMaxNodes = MAXNODES;
  int dataMinNodes = MINNODES;

  a_stream.Write(dataFileId);
  a_stream.Write(dataSize);
  a_stream.Write(dataNumDims);
  a_stream.Write(dataElemSize);
  a_stream.Write(dataElemRealSize);
  a_stream.Write(dataMaxNodes);
  a_stream.Write(dataMinNodes);

  // Recursively save tree
  bool result = SaveRec(m_root, a_stream);

  return result;
}

bool RTree::SaveRec(Node* a_node, RTFileStream& a_stream)
{
  a_stream.Write(a_node->m_level);
  a_stream.Write(a_node->m_count);

  if(a_node->IsInternalNode())  // not a leaf node
  {
    for(int index = 0; index < a_node->m_count; ++index)
    {
      Branch* curBranch = &a_node->m_branch[index];

      a_stream.WriteArray(curBranch->m_rect.m_min, 2);
      a_stream.WriteArray(curBranch->m_rect.m_max, 2);

      SaveRec(curBranch->m_child, a_stream);
    }
  }
  else // A leaf node
  {
    for(int index = 0; index < a_node->m_count; ++index)
    {
      Branch* curBranch = &a_node->m_branch[index];

      a_stream.WriteArray(curBranch->m_rect.m_min, 2);
      a_stream.WriteArray(curBranch->m_rect.m_max, 2);

      a_stream.Write(curBranch->m_data);
    }
  }

  return true; // Should do more error checking on I/O operations
}

void RTree::SetRoot(int id,int level)
{
    Node* node = m_root;
   
    node->m_level = level;
    node->m_id = id;
  
    std::cout << " Set root " << id  << std::endl;
}

void RTree::SetNode(int id, int parent_id,const double a_min[2], const double a_max[2])
{
    std::cout << " Set Node " << id << " To parent " << parent_id << std::endl;
    Node* parent_node = GetNode(parent_id);
    if (parent_node == NULL)
    {
        std::cout << parent_id << "Null child " << std::endl;
        return;
    }

    int pos_in_parent = parent_node->m_count;
    if (pos_in_parent >= MAXNODES)
    {
        std::cout << " Pos in parent is " << pos_in_parent << std::endl;
        std::cout << " !!!!INCREASE TMAXNODES!!!!!! ? "  << std::endl;
        return;
    }

    parent_node->m_count++;
    int parent_level = parent_node->m_level;

    Branch* branch = &parent_node->m_branch[pos_in_parent];

    branch->m_child = AllocNode(MAXNODES);
    branch->m_child->m_id = id;
    branch->m_child->m_level = parent_level-1;

    for (int axis = 0; axis < 2; ++axis)
    {
        branch->m_rect.m_min[axis] = a_min[axis];
        branch->m_rect.m_max[axis] = a_max[axis];
    }
}

void RTree::SetLeaf(int id, int parent_id, const double a_min[2], const double a_max[2], const int& a_dataId)
{
    Node* parent_node = GetNode(parent_id);
    int pos_in_parent = parent_node->m_count;
    parent_node->m_count++;
    int parent_level = parent_node->m_level;

    Branch* branch = &parent_node->m_branch[pos_in_parent];

    branch->m_child = NULL;
   // branch->m_child = AllocNode();
   // branch->m_child->m_id = id;
   // branch->m_child->m_level = parent_level - 1;

    branch->m_data = a_dataId;
    
    for (int axis = 0; axis < 2; ++axis)
    {
        branch->m_rect.m_min[axis] = a_min[axis];
        branch->m_rect.m_max[axis] = a_max[axis];
    }
   
}

RTree::Node* RTree::GetNode(int id)
{
    std::vector<Node*> toVisit;
    toVisit.push_back(m_root);

    while (!toVisit.empty()) {
        Node* a_node = toVisit.back();
        toVisit.pop_back();
        if (a_node->m_id == id)
        {
            return a_node;
        }
        if (a_node->IsInternalNode())
        {
            for (int index = 0; index < a_node->m_count; ++index)
            {
               
                toVisit.push_back(a_node->m_branch[index].m_child);
            }
        }
        else
        {
            for (int index = 0; index < a_node->m_count; ++index)
            {
                if (a_node->m_id == id)
                {
                    return a_node;
                }
            }
        }
    }
    return NULL;
}

std::vector<typename RTree::RectID> RTree::ListTreeID() const
{

  std::vector<RectID> treeList;
  std::vector<Node*> toVisit;
    
  toVisit.push_back(m_root);

  while (!toVisit.empty()) {
    Node* a_node = toVisit.back();
    toVisit.pop_back();
    if(a_node->IsInternalNode())
    {
      // This is an internal node in the tree
      for(int index=0; index < a_node->m_count; ++index)
      {
        RectID* rid = new RectID();
        
        rid->m_min[0] =a_node->m_branch[index].m_rect.m_min[0];
        rid->m_min[1] =a_node->m_branch[index].m_rect.m_min[1];
        rid->m_max[0] =a_node->m_branch[index].m_rect.m_max[0];
        rid->m_max[1] =a_node->m_branch[index].m_rect.m_max[1];
        rid->id =a_node->m_id;
        treeList.push_back(*rid);
        toVisit.push_back(a_node->m_branch[index].m_child);
      }
    }
    else
    {
      for(int index=0; index < a_node->m_count; ++index)
      {
          RectID* rid = new RectID();
          rid->m_min[0] =a_node->m_branch[index].m_rect.m_min[0];
          rid->m_min[1] =a_node->m_branch[index].m_rect.m_min[1];
          rid->m_max[0] =a_node->m_branch[index].m_rect.m_max[0];
          rid->m_max[1] =a_node->m_branch[index].m_rect.m_max[1];
          rid->id =a_node->m_id;
          rid->data =a_node->m_branch[index].m_data;
          treeList.push_back(*rid);
       // treeList.push_back(a_node->m_branch[index].m_rect);
        //std::cout << "Leaf::" << a_node->m_branch[index].m_data << " in " << a_node->m_id << std::endl;
      }
    }
  }
  return treeList;
}

#endif

