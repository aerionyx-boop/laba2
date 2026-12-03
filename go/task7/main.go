package main

import (
	"bufio"
	"fmt"
	"io"
	"os"
	"strconv"
	"strings"
)

type doublyList struct {
	head, tail *listNode
}

type listNode struct {
	value      string
	prev, next *listNode
}

func (l *doublyList) pushBack(value string) *listNode {
	node := &listNode{value: value, prev: l.tail}
	if l.tail == nil {
		l.head = node
	} else {
		l.tail.next = node
	}
	l.tail = node
	return node
}

func (l *doublyList) remove(node *listNode) {
	if node.prev == nil {
		l.head = node.next
	} else {
		node.prev.next = node.next
	}
	if node.next == nil {
		l.tail = node.prev
	} else {
		node.next.prev = node.prev
	}
}

func (l *doublyList) popFront() string {
	node := l.head
	l.remove(node)
	return node.value
}

func (l *doublyList) moveToBack(node *listNode) {
	if node == l.tail {
		return
	}
	l.remove(node)
	node.prev, node.next = l.tail, nil
	l.tail.next = node
	l.tail = node
}

type entry struct {
	node  *listNode
	value string
}

type LRUCache struct {
	capacity int
	order    doublyList
	keys     map[string]entry
}

func newLRUCache(capacity int) *LRUCache {
	return &LRUCache{capacity: capacity, keys: make(map[string]entry)}
}

func (cache *LRUCache) get(key string) string {
	item, found := cache.keys[key]
	if !found {
		return "-1"
	}
	cache.order.moveToBack(item.node)
	return item.value
}

func (cache *LRUCache) set(key, value string) {
	if cache.capacity == 0 {
		return
	}
	if item, found := cache.keys[key]; found {
		cache.order.moveToBack(item.node)
		item.value = value
		cache.keys[key] = item
		return
	}
	if len(cache.keys) == cache.capacity {
		delete(cache.keys, cache.order.popFront())
	}
	cache.keys[key] = entry{cache.order.pushBack(key), value}
}

func readCount(input io.Reader, message string) (int, error) {
	var token string
	if _, err := fmt.Fscan(input, &token); err != nil {
		return 0, fmt.Errorf("%s", message)
	}
	n, err := strconv.Atoi(token)
	if err != nil || n < 0 || strings.HasPrefix(token, "-") {
		return 0, fmt.Errorf("%s", message)
	}
	return n, nil
}

func run(input io.Reader, withCount, checkTail bool) error {
	capacity, err := readCount(input, "ожидалась неотрицательная ёмкость")
	if err != nil {
		return err
	}
	count := -1
	if withCount {
		count, err = readCount(input, "ожидалось неотрицательное число запросов")
		if err != nil {
			return err
		}
	}
	cache := newLRUCache(capacity)
	var results []string
	for i := 0; count < 0 || i < count; i++ {
		var operation, key, value string
		if _, err := fmt.Fscan(input, &operation); err != nil {
			if count < 0 && err == io.EOF {
				break
			}
			return fmt.Errorf("ожидалось %d запросов, получено %d", count, i)
		}
		switch operation {
		case "SET":
			if _, err := fmt.Fscan(input, &key, &value); err != nil {
				return fmt.Errorf("SET требует ключ и значение")
			}
			cache.set(key, value)
		case "GET":
			if _, err := fmt.Fscan(input, &key); err != nil {
				return fmt.Errorf("GET требует ключ")
			}
			results = append(results, cache.get(key))
		default:
			return fmt.Errorf("неизвестный запрос %q", operation)
		}
	}
	if checkTail && count >= 0 {
		var extra string
		if _, err := fmt.Fscan(input, &extra); err != io.EOF {
			return fmt.Errorf("число запросов не совпадает с Q")
		}
	}
	fmt.Println(strings.Join(results, " "))
	return nil
}

func main() {
	input := io.Reader(bufio.NewReader(os.Stdin))
	withCount := true
	if len(os.Args) == 1 {
		fmt.Println("Введите cap и Q, затем запросы:")
	} else {
		input = strings.NewReader(strings.Join(os.Args[1:], " "))
		if len(os.Args) == 2 || os.Args[2] == "SET" || os.Args[2] == "GET" {
			withCount = false
		}
	}
	if err := run(input, withCount, len(os.Args) > 1); err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка:", err)
		os.Exit(1)
	}
}
