#pragma once

#include <cstddef>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T>
class List
{
    struct Link
    {
        Link* prev;
        Link* next;
    };

    struct Node : Link
    {
        template <typename U>
        Node(U&& value, Link* prev, Link* next)
            : Link{prev, next}, value(std::forward<U>(value))
        {
        }

        T value;
    };

public:
    template <bool IsConst>
    class BasicIterator
    {
        friend class List;
        template <bool>
        friend class BasicIterator;

        using LinkPointer = std::conditional_t<IsConst, const Link*, Link*>;
        using NodePointer = std::conditional_t<IsConst, const Node*, Node*>;

        explicit BasicIterator(LinkPointer current) noexcept : current_(current) {}

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<IsConst, const T*, T*>;
        using reference = std::conditional_t<IsConst, const T&, T&>;

        BasicIterator() noexcept = default;

        template <bool OtherConst>
        requires (IsConst && !OtherConst)
        BasicIterator(const BasicIterator<OtherConst>& other) noexcept
            : current_(other.current_)
        {
        }

        reference operator*() const noexcept
        {
            return static_cast<NodePointer>(current_)->value;
        }

        pointer operator->() const noexcept
        {
            return std::addressof(**this);
        }

        BasicIterator& operator++() noexcept
        {
            current_ = current_->next;
            return *this;
        }

        BasicIterator operator++(int) noexcept
        {
            BasicIterator previous = *this;
            ++*this;
            return previous;
        }

        BasicIterator& operator--() noexcept
        {
            current_ = current_->prev;
            return *this;
        }

        BasicIterator operator--(int) noexcept
        {
            BasicIterator previous = *this;
            --*this;
            return previous;
        }

        template <bool OtherConst>
        bool operator==(const BasicIterator<OtherConst>& other) const noexcept
        {
            return current_ == other.current_;
        }

    private:
        LinkPointer current_ = nullptr;
    };

    using iterator = BasicIterator<false>;
    using const_iterator = BasicIterator<true>;

    List() noexcept
        : sentinel_{&sentinel_, &sentinel_}
    {
    }

    // Конструктор копирования
    List(const List& other)
        : List()
    {
        for (const Link* current = other.sentinel_.next;
             current != &other.sentinel_;
             current = current->next)
        {
            push_back(static_cast<const Node*>(current)->value);
        }
    }

    // Конструктор перемещения
    List(List&& other) noexcept
        : List()
    {
        take_nodes_from(other);
    }

    ~List()
    {
        clear();
    }

    // Копирующее присваивание
    List& operator=(const List& other)
    {
        if (this != &other)
        {
            List copy(other);
            clear();
            take_nodes_from(copy);
        }
        return *this;
    }

    // Перемещающее присваивание
    List& operator=(List&& other) noexcept
    {
        if (this != &other)
        {
            clear();
            take_nodes_from(other);
        }
        return *this;
    }

    bool empty() const noexcept
    {
        return size_ == 0;
    }

    std::size_t size() const noexcept
    {
        return size_;
    }

    iterator begin() noexcept
    {
        return iterator(sentinel_.next);
    }

    const_iterator begin() const noexcept
    {
        return const_iterator(sentinel_.next);
    }

    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    iterator end() noexcept
    {
        return iterator(&sentinel_);
    }

    const_iterator end() const noexcept
    {
        return const_iterator(&sentinel_);
    }

    const_iterator cend() const noexcept
    {
        return end();
    }

    T& front()
    {
        require_nonempty();
        return *begin();
    }

    const T& front() const
    {
        require_nonempty();
        return *begin();
    }

    T& back()
    {
        require_nonempty();
        return *std::prev(end());
    }

    const T& back() const
    {
        require_nonempty();
        return *std::prev(end());
    }

    void push_front(const T& value)
    {
        insert_before(sentinel_.next, value);
    }

    void push_front(T&& value)
    {
        insert_before(sentinel_.next, std::move(value));
    }

    void push_back(const T& value)
    {
        insert_before(&sentinel_, value);
    }

    void push_back(T&& value)
    {
        insert_before(&sentinel_, std::move(value));
    }

    void pop_front()
    {
        erase(begin());
    }

    void pop_back()
    {
        erase(const_iterator(sentinel_.prev));
    }

    // Позиция принадлежит этому списку. Вставка перед end() добавляет элемент в конец.
    iterator insert(const_iterator pos, const T& value)
    {
        return insert_before(const_cast<Link*>(pos.current_), value);
    }

    iterator insert(const_iterator pos, T&& value)
    {
        return insert_before(const_cast<Link*>(pos.current_), std::move(value));
    }

    // Возвращает позицию после удалённого узла.
    iterator erase(const_iterator pos)
    {
        if (pos == cend())
        {
            throw std::out_of_range("List::erase: cannot erase end()");
        }

        Link* node = const_cast<Link*>(pos.current_);
        Link* next = node->next;
        node->prev->next = next;
        next->prev = node->prev;
        delete static_cast<Node*>(node);
        --size_;
        return iterator(next);
    }

    void clear() noexcept
    {
        Link* current = sentinel_.next;
        while (current != &sentinel_)
        {
            Link* next = current->next;
            delete static_cast<Node*>(current);
            current = next;
        }

        sentinel_.next = &sentinel_;
        sentinel_.prev = &sentinel_;
        size_ = 0;
    }

private:
    void require_nonempty() const
    {
        if (empty())
        {
            throw std::out_of_range("List: empty list");
        }
    }

    template <typename U>
    iterator insert_before(Link* next, U&& value)
    {
        Link* previous = next->prev;
        Node* node = new Node(std::forward<U>(value), previous, next);
        previous->next = node;
        next->prev = node;
        ++size_;
        return iterator(node);
    }

    void take_nodes_from(List& other) noexcept
    {
        if (other.empty())
        {
            return;
        }

        sentinel_.next = other.sentinel_.next;
        sentinel_.prev = other.sentinel_.prev;
        sentinel_.next->prev = &sentinel_;
        sentinel_.prev->next = &sentinel_;
        size_ = other.size_;

        other.sentinel_.next = &other.sentinel_;
        other.sentinel_.prev = &other.sentinel_;
        other.size_ = 0;
    }

    Link sentinel_;
    std::size_t size_ = 0;
};
