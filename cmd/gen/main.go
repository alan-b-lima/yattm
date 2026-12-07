package main

import (
	_ "embed"
	"encoding/json/v2"
	"fmt"
	"os"
	"path/filepath"

	"github.com/alan-b-lima/yattm"
)

func main() {
	var input, output string

	switch len(os.Args) {
	case 2:
		input = os.Args[1]

	case 3:
		input, output = os.Args[1], os.Args[2]
	}

	if output == "" {
		ext := filepath.Ext(input)
		if ext != ".json" {
			fmt.Println("yattm <input.json> [ <output.yattm> ]")
			return
		}

		output = input[:len(input)-len(ext)] + ".yattm"
	}

	w, err := parseWeb(input)
	if err != nil {
		fmt.Printf("%T %v\n", err, err)
		return
	}

	var b yattm.BinForm
	if err := b.Init(&w); err != nil {
		fmt.Println(err)
		return
	}

	buf, _ := b.MarshalBinary()
	if err := os.WriteFile(output, buf, 0o666); err != nil {
		fmt.Println(err)
		return
	}
}

func parseWeb(filename string) (yattm.WebForm, error) {
	file, err := os.Open(filename)
	if err != nil {
		return yattm.WebForm{}, err
	}
	defer file.Close()

	var w yattm.WebForm
	err = json.UnmarshalRead(
		file, &w,
		json.RejectUnknownMembers(true),
	)
	if err != nil {
		return yattm.WebForm{}, err
	}

	return w, nil
}
