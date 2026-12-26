#pragma once
#include <string>
#include "MyArrayList.h"
#include "MyLinkedList.h"

namespace datastructures {

    class BranchTree {
    public:
        struct Node {
            std::string name;
            Node* parent;
            std::string forkCommitId;

            MyLinkedList<std::string> commits;
            MyArrayList<Node*> children;

            Node(const std::string& name,
                Node* parent,
                const std::string& forkCommitId)
                : name(name), parent(parent),
                forkCommitId(forkCommitId) {
            }
        };

    private:
        Node* root = nullptr;

        Node* findNode(Node* node,
            const std::string& name) const {
            if (!node)
                return nullptr;

            if (node->name == name)
                return node;

            for (int i = 0; i < node->children.size(); i++) {
                Node* result = findNode(
                    node->children.get(i), name
                );

                if (result)
                    return result;
            }

            return nullptr;
        }

        void collectNames(
            const Node* node,
            MyArrayList<std::string>& names) const {

            if (!node)
                return;

            names.add(node->name);

            for (int i = 0; i < node->children.size(); i++)
                collectNames(node->children.get(i), names);
        }

        void destroy(Node* node) {
            if (!node)
                return;

            for (int i = 0; i < node->children.size(); i++)
                destroy(node->children.get(i));

            delete node;
        }

    public:
        BranchTree() = default;

        BranchTree(const BranchTree&) = delete;
        BranchTree& operator=(const BranchTree&) = delete;

        ~BranchTree() {
            clear();
        }

        void initialize() {
            if (root)
                throw core::VcsException(
                    "Branch tree already initialized"
                );

            root = new Node("main", nullptr, "");
        }

        Node* find(const std::string& name) {
            return findNode(root, name);
        }

        const Node* find(const std::string& name) const {
            return findNode(root, name);
        }

        void addBranch(const std::string& name,
            const std::string& parentName,
            const std::string& forkCommitId) {

            if (find(name))
                throw core::VcsException(
                    "Branch already exists"
                );

            Node* parent = find(parentName);

            if (!parent)
                throw core::VcsException(
                    "Parent branch not found"
                );

            Node* child = new Node(
                name, parent, forkCommitId
            );

            parent->children.add(child);
        }

        void addCommit(const std::string& branchName,
            const std::string& commitId) {

            Node* branch = find(branchName);

            if (!branch)
                throw core::VcsException("Branch not found");

            branch->commits.add(commitId);
        }

        MyArrayList<std::string> listBranches() const {
            MyArrayList<std::string> names;
            collectNames(root, names);
            return names;
        }

        void clear() {
            destroy(root);
            root = nullptr;
        }
    };
}