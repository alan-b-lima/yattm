package yattm

import (
	"strconv"
)

const (
	Name = "YATTM"

	Major = 0
	Minor = 0
	Patch = 0
)

func Version() string {
	return version
}

var version = strconv.Itoa(Major) + "." + strconv.Itoa(Minor) + "." + strconv.Itoa(Patch)
