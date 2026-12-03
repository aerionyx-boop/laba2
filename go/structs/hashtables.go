package structs

import (
	"fmt"
	"io"
)

type HashFunc func(string) uint64

func StringHash(key string) uint64 {
	hash := uint64(14695981039346656037)
	for i := 0; i < len(key); i++ {
		hash ^= uint64(key[i])
		hash *= 1099511628211
	}
	return hash
}

func secondaryHash(key string) uint64 {
	var hash uint64
	for i := len(key) - 1; i >= 0; i-- {
		hash = hash*131 + uint64(key[i])
	}
	return hash
}

type Probing int

const (
	Linear Probing = iota
	DoubleHash
)

type slotState byte

const (
	empty slotState = iota
	occupied
	deleted
)

type probeSlot struct {
	key, value string
	state      slotState
}

type ProbingHashTable struct {
	slots      []probeSlot
	size, used int
	method     Probing
	hash       HashFunc
}

type Search struct {
	Index  int
	Found  bool
	Probes int
}

func NewProbingHashTable(method Probing, capacity int, hash HashFunc) *ProbingHashTable {
	if capacity < 2 || capacity&(capacity-1) != 0 {
		panic("ёмкость должна быть степенью двойки")
	}
	return &ProbingHashTable{slots: make([]probeSlot, capacity), method: method, hash: hash}
}

func (t *ProbingHashTable) Capacity() int { return len(t.slots) }

func (t *ProbingHashTable) Index(key string) int {
	return int(t.hash(key) % uint64(t.Capacity()))
}

func (t *ProbingHashTable) Find(key string) Search {
	mask := len(t.slots) - 1
	index, firstDeleted := t.Index(key), len(t.slots)
	step := 1
	if t.method == DoubleHash {
		step = int(secondaryHash(key)&uint64(mask)) | 1
	}
	for probes := 1; probes <= len(t.slots); probes++ {
		slot := t.slots[index]
		if slot.state == empty {
			if firstDeleted != len(t.slots) {
				index = firstDeleted
			}
			return Search{index, false, probes}
		}
		if slot.state == occupied && slot.key == key {
			return Search{index, true, probes}
		}
		if slot.state == deleted && firstDeleted == len(t.slots) {
			firstDeleted = index
		}
		index = (index + step) & mask
	}
	return Search{firstDeleted, false, len(t.slots)}
}

func (t *ProbingHashTable) occupy(index int, key, value string) {
	if t.slots[index].state == empty {
		t.used++
	}
	t.slots[index] = probeSlot{key, value, occupied}
	t.size++
}

func (t *ProbingHashTable) rehash(capacity int) {
	next := NewProbingHashTable(t.method, capacity, t.hash)
	for _, slot := range t.slots {
		if slot.state == occupied {
			next.occupy(next.Find(slot.key).Index, slot.key, slot.value)
		}
	}
	*t = *next
}

func (t *ProbingHashTable) Insert(key, value string) int {
	result := t.Find(key)
	probes := result.Probes
	if result.Found {
		t.slots[result.Index].value = value
		return probes
	}
	capacity := len(t.slots)
	grow := t.size+1 > capacity*3/4
	compact := t.used+1 > capacity-capacity/8 && t.slots[result.Index].state == empty
	if grow || compact {
		if grow {
			capacity *= 2
		}
		t.rehash(capacity)
		result = t.Find(key)
		probes += result.Probes
	}
	t.occupy(result.Index, key, value)
	return probes
}

func (t *ProbingHashTable) Remove(key string) Search {
	result := t.Find(key)
	if result.Found {
		t.slots[result.Index] = probeSlot{state: deleted}
		t.size--
	}
	return result
}

func (t *ProbingHashTable) Print(out io.Writer) {
	for index, slot := range t.slots {
		fmt.Fprintf(out, "[%d]", index)
		if slot.state == occupied {
			fmt.Fprintf(out, " -> (%s: %s)", slot.key, slot.value)
		}
		fmt.Fprintln(out)
	}
}
