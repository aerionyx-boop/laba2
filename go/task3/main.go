package main

import (
	"bufio"
	"fmt"
	"lab2/structs"
	"os"
	"sort"
	"strconv"
	"strings"
)

func partition(target uint64, numbers []uint64) ([][]uint64, error) {
	impossible := fmt.Errorf("разбиение невозможно")
	var total uint64
	for _, number := range numbers {
		if number > target {
			return nil, impossible
		}
		if total > ^uint64(0)-number {
			return nil, fmt.Errorf("сумма элементов слишком велика")
		}
		total += number
	}
	if total == 0 || total%target != 0 {
		return nil, impossible
	}
	sort.Slice(numbers, func(i, j int) bool { return numbers[i] > numbers[j] })
	groups := make([][]uint64, int(total/target))
	sums := make([]uint64, len(groups))
	var fill func(int) bool
	fill = func(index int) bool {
		if index == len(numbers) {
			return true
		}
		seen := structs.NewSet()
		number := numbers[index]
		for group, sum := range sums {
			if number > target-sum || !seen.Add(fmt.Sprint(sum)) {
				continue
			}
			groups[group] = append(groups[group], number)
			sums[group] += number
			if fill(index + 1) {
				return true
			}
			groups[group] = groups[group][:len(groups[group])-1]
			sums[group] = sum
		}
		return false
	}
	if !fill(0) {
		return nil, impossible
	}
	return groups, nil
}

func listFields(line string) []string {
	if label, values, ok := strings.Cut(line, "="); ok && strings.TrimSpace(label) == "S" {
		line = values
	}
	return strings.Fields(strings.NewReplacer("{", " ", "}", " ", "[", " ", "]", " ", ",", " ").Replace(line))
}

func runPartition(args []string) error {
	if len(args) < 2 {
		return fmt.Errorf("укажи целевую сумму и элементы множества")
	}
	target, err := natural(args[0])
	if err != nil {
		return err
	}
	set := structs.NewSet()
	numbers := make([]uint64, 0, len(args)-1)
	for _, token := range args[1:] {
		value, err := natural(token)
		if err != nil {
			return err
		}
		if set.Add(strconv.FormatUint(value, 10)) {
			numbers = append(numbers, value)
		}
	}
	groups, err := partition(target, numbers)
	if err == nil {
		formatted := make([]string, len(groups))
		for i, group := range groups {
			values := make([]string, len(group))
			for j, value := range group {
				values[j] = strconv.FormatUint(value, 10)
			}
			formatted[i] = "{" + strings.Join(values, ", ") + "}"
		}
		fmt.Println(strings.Join(formatted, " и "))
	}
	return err
}

func natural(token string) (uint64, error) {
	value, err := strconv.ParseUint(strings.TrimPrefix(token, "+"), 10, 64)
	if err != nil || value == 0 {
		return 0, fmt.Errorf("ожидалось положительное целое число: %q", token)
	}
	return value, nil
}

func main() {
	args := os.Args[1:]
	if len(args) == 0 {
		input := bufio.NewReader(os.Stdin)
		fmt.Print("Множество (например, {4, 10, 5, 1, 3, 7}): ")
		line, _ := input.ReadString('\n')
		fmt.Print("Сумма каждого подмножества: ")
		target, _ := input.ReadString('\n')
		args = append([]string{strings.TrimSpace(target)}, listFields(line)...)
	}
	if err := runPartition(args); err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка:", err)
		os.Exit(1)
	}
}
