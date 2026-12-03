package main

import (
	"bufio"
	"fmt"
	"io"
	"lab2/structs"
	"os"
	"strings"
)

func listFields(line string) []string {
	if label, values, ok := strings.Cut(line, "="); ok && strings.TrimSpace(label) == "S" {
		line = values
	}
	return strings.Fields(strings.NewReplacer("{", " ", "}", " ", "[", " ", "]", " ", ",", " ").Replace(line))
}

func writeSubsequences(writer io.Writer, input *structs.MyArray) error {
	current := structs.MyArray{}
	if _, err := io.WriteString(writer, "[{}"); err != nil {
		return err
	}
	var visit func(start, remaining int) error
	visit = func(start, remaining int) error {
		if remaining == 0 {
			_, err := fmt.Fprintf(writer, ", {%s}", strings.Join(current.GetData(), ", "))
			return err
		}
		seen := structs.NewSet()
		for i := start; i <= input.Length()-remaining; i++ {
			value, _ := input.Get(i)
			if seen.Add(value) {
				current.PushBack(value)
				if err := visit(i+1, remaining-1); err != nil {
					return err
				}
				current.PopBack()
			}
		}
		return nil
	}
	for size := 1; size <= input.Length(); size++ {
		if err := visit(0, size); err != nil {
			return err
		}
	}
	_, err := io.WriteString(writer, "]\n")
	return err
}

func main() {
	args := os.Args[1:]
	if len(args) == 0 {
		fmt.Print("Массив: ")
		line, _ := bufio.NewReader(os.Stdin).ReadString('\n')
		args = listFields(line)
	}
	var input structs.MyArray
	for _, value := range args {
		input.PushBack(value)
	}
	output := bufio.NewWriter(os.Stdout)
	if err := writeSubsequences(output, &input); err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка:", err)
		os.Exit(1)
	}
	if err := output.Flush(); err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка:", err)
		os.Exit(1)
	}
}
