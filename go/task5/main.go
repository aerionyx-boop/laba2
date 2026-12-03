package main

import (
	"bufio"
	"fmt"
	"io"
	"os"
	"strconv"
	"strings"

	"lab2/structs"
)

func main() {
	tree := &structs.LevelSearchTree{}
	if len(os.Args) == 1 {
		fmt.Print("Введите числа (0 — конец ввода): ")
		input := bufio.NewReader(os.Stdin)
		for {
			var token string
			if _, err := fmt.Fscan(input, &token); err != nil {
				if err != io.EOF {
					fmt.Fprintln(os.Stderr, "Ошибка чтения ключей:", err)
					os.Exit(1)
				}
				break
			}
			key := parseKey(token)
			if key == 0 {
				break
			}
			tree.Insert(key)
		}
	} else {
		for _, token := range os.Args[1:] {
			tree.Insert(parseKey(token))
		}
	}
	var result []string
	for _, key := range tree.RightView() {
		result = append(result, strconv.FormatInt(key, 10))
	}
	fmt.Println(strings.Join(result, ", "))
}

func parseKey(token string) int64 {
	key, err := strconv.ParseInt(token, 10, 64)
	if err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка: ожидалось целое число:", token)
		os.Exit(1)
	}
	return key
}
