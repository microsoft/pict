// ------------------------------------------------------------------------------
// Simplified trie; not thread-safe
// ------------------------------------------------------------------------------
#pragma once

#include <iterator>
#include <map>
#include <memory>

//
//
//
template <class Item, class Compare>
class trienode
{
public:
    typedef std::map< Item, std::unique_ptr<trienode>, Compare > TNodes;

    TNodes children;
    bool   valid = false;
};

//
//
//
template <class Col, class Compare>
class trie
{
    typedef trienode<typename Col::value_type, Compare> Node;

public:
    const Node* get_root() const { return &m_root; }

    void insert( const Col &t )
    {
        Node* current = &m_root;
        for( const auto& item : t )
        {
            auto found = current->children.find( item );
            if( found == current->children.end() )
            {
                found = current->children.emplace( item, std::unique_ptr<Node>( new Node ) ).first;
            }
            current = found->second.get();
        }
        current->valid = true;
    }

    //
    // trienodes are not deallocated when an element is erased
    // this is for perf reasons; memory usage is not that important
    // the whole structure will be torn down in d'tor
    //
    void erase( const Col& t )
    {
        Node* node = pfind( t );
        if( nullptr == node ) return;
        node->valid = false;
    }

    // Stored paths and the query use the same term order. Match a subsequence
    // of the query instead of trying every permutation as a prefix.
    bool contains_subset( const Col &t ) const
    {
        // Preserve the deriver's special handling of empty exclusions.
        return t.empty() ? m_root.valid : find_subset( &m_root, t.begin(), t.end() );
    }

private:
    Node m_root;

    //
    //
    //
    Node* pfind( const Col &t )
    {
        Node* current = &m_root;
        for( const auto& item : t )
        {
            auto found = current->children.find( item );
            if( found == current->children.end() ) return( nullptr );

            current = found->second.get();
        }
        return( current->valid ? current : nullptr );
    }

    //
    //
    //
    static bool find_subset( const Node* node, typename Col::const_iterator first,
                             typename Col::const_iterator last )
    {
        if( node->children.empty() ) return false;

        for( ; first != last; ++first )
        {
            auto found = node->children.find( *first );
            if( found == node->children.end() ) continue;

            const Node* child = found->second.get();
            if( child->valid || find_subset( child, std::next( first ), last ) )
                return true;
        }
        return false;
    }
};

