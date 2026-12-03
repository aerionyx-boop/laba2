package main

import (
	"bufio"
	"fmt"
	"os"
	"strconv"
	"strings"

	"lab2/structs"
)

func isNumber(s string) bool {
	if s == "" {
		return false
	}
	for _, c := range s {
		if c < '0' || c > '9' {
			return false
		}
	}
	return true
}

func fold(key string, expression *strings.Builder) uint64 {
	var sum uint64
	digits := isNumber(key)
	for start := 0; start < len(key); start += 3 {
		part := key[start:min(start+3, len(key))]
		var value uint64
		for i := 0; i < len(part); i++ {
			if digits {
				value = value*10 + uint64(part[i]-'0')
			} else {
				value = value*256 + uint64(part[i])
			}
		}
		sum += value
		if expression != nil {
			if start != 0 {
				expression.WriteByte('+')
			}
			if digits {
				expression.WriteString(part)
			} else {
				expression.WriteString(strconv.FormatUint(value, 10))
			}
		}
	}
	return sum
}

func foldHash(key string) uint64 {
	return fold(key, nil)
}

func main() {
	table := structs.NewProbingHashTable(structs.DoubleHash, 8, foldHash)
	show := func(key string) {
		var expression strings.Builder
		hash := fold(key, &expression)
		table.Insert(key, strconv.FormatUint(hash, 10))
		fmt.Printf("%s = %d\n", expression.String(), hash)
		if len(os.Args) == 1 {
			fmt.Printf("Начальный индекс: %d, ячейка после пробирования: %d\n",
				table.Index(key), table.Find(key).Index)
		}
	}
	if len(os.Args) > 1 {
		for _, key := range os.Args[1:] {
			show(key)
		}
		return
	}
	fmt.Println("Введите ключи через пробел (Ctrl+D — конец ввода):")
	input := bufio.NewReader(os.Stdin)
	for {
		var key string
		if _, err := fmt.Fscan(input, &key); err != nil {
			break
		}
		show(key)
	}
	fmt.Println("\nТаблица с двойным хешированием и свёрткой:")
	table.Print(os.Stdout)
}
