package main

import (
	"bufio"
	"fmt"
	"lab2/structs"
	"os"
	"strconv"
	"strings"
)

const expressionLimit int64 = 2_000_000_000

func evaluate(expression string) (int64, error) {
	values, operators := &structs.MyStack{}, &structs.MyStack{}
	precedence := map[string]int{"+": 1, "-": 1, "*": 2, "u+": 3, "u-": 3}
	invalid := fmt.Errorf("некорректное выражение")
	apply := func() error {
		operator, _ := operators.Pop()
		if operator == "(" || values.Length() == 0 {
			return invalid
		}
		token, _ := values.Pop()
		right, _ := strconv.ParseInt(token, 10, 64)
		result := right
		switch operator {
		case "u-":
			result = -right
		case "u+":
		default:
			if values.Length() == 0 {
				return invalid
			}
			token, _ := values.Pop()
			left, _ := strconv.ParseInt(token, 10, 64)
			switch operator {
			case "+":
				result = left + right
			case "-":
				result = left - right
			case "*":
				result = left * right
			}
		}
		if result < -expressionLimit || result > expressionLimit {
			return fmt.Errorf("результат операции вне допустимого диапазона")
		}
		values.Push(strconv.FormatInt(result, 10))
		return nil
	}

	needValue := true
	for i := 0; i < len(expression); {
		token := expression[i]
		switch {
		case strings.ContainsRune(" \t\r\n", rune(token)):
			i++
			continue
		case token >= '0' && token <= '9':
			if !needValue {
				return 0, invalid
			}
			start := i
			for i < len(expression) && expression[i] >= '0' && expression[i] <= '9' {
				i++
			}
			number, err := strconv.ParseInt(expression[start:i], 10, 64)
			if err != nil || number > expressionLimit {
				return 0, fmt.Errorf("число вне допустимого диапазона")
			}
			values.Push(strconv.FormatInt(number, 10))
			needValue = false
			continue
		case token == '(' && needValue:
			operators.Push("(")
		case token == ')' && !needValue:
			for operators.Length() > 0 && operators.Peek() != "(" {
				if err := apply(); err != nil {
					return 0, err
				}
			}
			if operators.Length() == 0 {
				return 0, invalid
			}
			operators.Pop()
		case needValue && (token == '+' || token == '-'):
			operators.Push("u" + string(token))
		case !needValue && (token == '+' || token == '-' || token == '*'):
			operator := string(token)
			for operators.Length() > 0 && precedence[operators.Peek()] >= precedence[operator] {
				if err := apply(); err != nil {
					return 0, err
				}
			}
			operators.Push(operator)
			needValue = true
		default:
			return 0, invalid
		}
		i++
	}
	if needValue {
		return 0, invalid
	}
	for operators.Length() > 0 {
		if err := apply(); err != nil {
			return 0, err
		}
	}
	if values.Length() != 1 {
		return 0, invalid
	}
	result, _ := values.Pop()
	return strconv.ParseInt(result, 10, 64)
}

func main() {
	expression := strings.Join(os.Args[1:], " ")
	if len(os.Args) == 1 {
		fmt.Print("Ввод: ")
		expression, _ = bufio.NewReader(os.Stdin).ReadString('\n')
	}
	result, err := evaluate(expression)
	if err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка:", err)
		os.Exit(1)
	}
	fmt.Println(result)
}
