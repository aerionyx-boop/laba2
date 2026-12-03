package main

import (
	"encoding/json"
	"errors"
	"flag"
	"fmt"
	"lab2/structs"
	"os"
	"path/filepath"
	"sort"
	"strings"
)

const defaultSet = "default"

type setValues []string

func (values *setValues) UnmarshalJSON(data []byte) error {
	var items []*string
	if err := json.Unmarshal(data, &items); err != nil {
		return err
	}
	if items == nil {
		return fmt.Errorf("множество должно быть массивом строк")
	}
	decoded := make(setValues, len(items))
	for i, item := range items {
		if item == nil {
			return fmt.Errorf("элемент множества должен быть строкой")
		}
		decoded[i] = *item
	}
	*values = decoded
	return nil
}

func setQuery(path, query string) (string, error) {
	parts := strings.Fields(query)
	if path == "" || len(parts) < 2 {
		return "", fmt.Errorf("укажи --file и --query 'SETADD имя элемент' или 'PRINT имя'")
	}
	operation, name, key := parts[0], parts[1], ""
	switch operation {
	case "SETADD", "SETDEL", "SET_AT":
		if len(parts) == 2 {
			name, key = defaultSet, parts[1]
		} else {
			key = strings.Join(parts[2:], " ")
		}
	case "PRINT":
		if len(parts) != 2 {
			return "", fmt.Errorf("ожидается PRINT имя")
		}
	default:
		return "", fmt.Errorf("неизвестная команда множества %q", operation)
	}

	sets := make(map[string]setValues)
	raw, err := os.ReadFile(path)
	switch {
	case err == nil:
		if strings.HasPrefix(strings.TrimSpace(string(raw)), "[") {
			var legacy setValues
			if err := json.Unmarshal(raw, &legacy); err != nil {
				return "", fmt.Errorf("некорректный JSON-файл множества: %w", err)
			}
			sets[defaultSet] = legacy
		} else {
			if err := json.Unmarshal(raw, &sets); err != nil {
				return "", fmt.Errorf("некорректный JSON-файл множеств: %w", err)
			}
			if sets == nil {
				return "", fmt.Errorf("ожидается JSON-объект с именованными множествами")
			}
		}
	case !errors.Is(err, os.ErrNotExist):
		return "", err
	}

	set := structs.NewSet()
	values, exists := sets[name]
	for _, value := range values {
		set.Add(value)
	}
	switch operation {
	case "PRINT":
		if !exists {
			return "", fmt.Errorf("множество %q не найдено", name)
		}
		values := sortedSetValues(set)
		var text strings.Builder
		for _, value := range values {
			text.WriteString(value)
			text.WriteByte(' ')
		}
		return fmt.Sprintf("%s: { %s} (size %d)", name, text.String(), len(values)), nil
	case "SET_AT":
		if set.Contains(key) {
			return "-> TRUE", nil
		}
		return "-> FALSE", nil
	case "SETADD":
		if !set.Add(key) {
			return "-> " + key + " already in set", nil
		}
	case "SETDEL":
		if !set.Remove(key) {
			return "-> ERROR: " + key + " not in set", nil
		}
	}
	sets[name] = sortedSetValues(set)
	return "-> " + key, saveSets(path, sets)
}

func sortedSetValues(set *structs.MySet) []string {
	values := set.GetData()
	sort.Strings(values)
	return values
}

func saveSets(path string, sets map[string]setValues) error {
	file, err := os.CreateTemp(filepath.Dir(path), ".lab2-set-*")
	if err != nil {
		return err
	}
	defer os.Remove(file.Name())
	encoder := json.NewEncoder(file)
	encoder.SetIndent("", "  ")
	writeErr := encoder.Encode(sets)
	closeErr := file.Close()
	if writeErr != nil {
		return writeErr
	}
	if closeErr != nil {
		return closeErr
	}
	return os.Rename(file.Name(), path)
}

func main() {
	path := flag.String("file", "sets.json", "файл множеств")
	query := flag.String("query", "", "команда множества")
	flag.Parse()
	if flag.NArg() != 0 {
		fmt.Fprintln(os.Stderr, "Ошибка: запрос с пробелами возьми в кавычки")
		os.Exit(1)
	}
	result, err := setQuery(*path, *query)
	if err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка:", err)
		os.Exit(1)
	}
	fmt.Println(result)
}
