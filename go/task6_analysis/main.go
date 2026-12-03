package main

import (
	"fmt"
	"os"
	"sort"
	"time"

	"lab2/structs"
)

type measurement struct {
	probes, nanoseconds float64
}

func measure(count int, operation func(int) int) measurement {
	start := time.Now()
	probes := 0
	for i := 0; i < count; i++ {
		probes += operation(i)
	}
	return measurement{float64(probes) / float64(count), float64(time.Since(start).Nanoseconds()) / float64(count)}
}

var methods = []struct {
	name string
	mode structs.Probing
}{
	{"Линейное пробирование", structs.Linear},
	{"Двойное хеширование", structs.DoubleHash},
}

func demo() {
	fmt.Println("=== Демонстрация (8 ячеек) ===")
	for _, method := range methods {
		table := structs.NewProbingHashTable(method.mode, 8, func(string) uint64 { return 0 })
		fmt.Println(method.name)
		for _, key := range []string{"a", "b", "c"} {
			table.Insert(key, key)
		}
		table.Print(os.Stdout)
		table.Remove("a")
		found := "не найден"
		if table.Find("c").Found {
			found = "найден"
		}
		fmt.Println("После удаления a: поиск c ->", found)
	}
}

const capacity = 4096
const repeats = 7

func makeKeys() []string {
	state := uint64(1)
	unique := make(map[string]bool, capacity*2)
	keys := make([]string, 0, capacity*2)
	for len(keys) < capacity*2 {
		state = state * 48271 % 2147483647
		key := fmt.Sprintf("%06d", state%1000000)
		if !unique[key] {
			unique[key] = true
			keys = append(keys, key)
		}
	}
	return keys
}

func measureOperations(mode structs.Probing, keys []string, count int) [4]measurement {
	var timings [4][repeats]float64
	var result [4]measurement
	for trial := 0; trial < repeats; trial++ {
		table := structs.NewProbingHashTable(mode, capacity, structs.StringHash)
		result = [4]measurement{
			measure(count, func(i int) int { return table.Insert(keys[i], keys[i]) }),
			measure(count, func(i int) int { return table.Find(keys[i]).Probes }),
			measure(count, func(i int) int { return table.Find(keys[capacity+i]).Probes }),
			measure(count, func(i int) int { return table.Remove(keys[i]).Probes }),
		}
		for op, value := range result {
			timings[op][trial] = value.nanoseconds
		}
	}
	for op := range result {
		sort.Float64s(timings[op][:])
		result[op].nanoseconds = timings[op][repeats/2]
	}
	return result
}

func analysis() {
	keys := makeKeys()
	fmt.Println("\n=== Эмпирический анализ ===")
	fmt.Printf("Числа для каждой операции: среднее число проб / нс на операцию (медиана %d замеров).\n", repeats)
	for _, percent := range []int{25, 50, 75} {
		count := capacity * percent / 100
		fmt.Printf("Заполнение %d%% (%d / %d)\n", percent, count, capacity)
		for _, method := range methods {
			results := measureOperations(method.mode, keys, count)
			insert, hit, miss, remove := results[0], results[1], results[2], results[3]
			fmt.Printf("%s: вставка %.2f / %.2f, попадание %.2f / %.2f, промах %.2f / %.2f, удаление %.2f / %.2f\n",
				method.name, insert.probes, insert.nanoseconds, hit.probes, hit.nanoseconds,
				miss.probes, miss.nanoseconds, remove.probes, remove.nanoseconds)
		}
	}
}

func main() {
	demo()
	analysis()
}
