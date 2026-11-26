package yattm

import (
	"encoding/json/jsontext"
	"encoding/json/v2"
	"errors"
	"fmt"
	"iter"
	"reflect"
)

type (
	Day  uint8
	Time uint16

	Days struct{ i uint8 }
	Week struct{ i [6]uint16 }
)

const (
	Monday Day = iota
	Tuesday
	Wednesday
	Thursday
	Friday
	Saturday
)

const (
	T08 Time = iota + 8
	T09
	T10
	T11
	T12
	T13
	T14
	T15
	T16
	T17
	T18
	T19
	T20
	T21
	T22

	TMin = T08
	TMax = T22
)

var (
	ErrDayUnknown     = errors.New("unknown day")
	ErrTimeOutOfRange = errors.New("time out of range")
)

var (
	EmptyDays Days
	FullDays  Days
)

func init() {
	for d := Monday; d <= Saturday; d++ {
		FullDays.Set(d)
	}
}

func (s Days) At(d Day) bool {
	return d <= Saturday && s.i&(1<<d) != 0
}

func (s Days) Seq() iter.Seq[Day] {
	return func(yield func(Day) bool) {
		for d := Monday; d <= Saturday; d++ {
			if s.At(d) && !yield(d) {
				return
			}
		}
	}
}

func (s *Days) Set(ds ...Day) {
	for _, d := range ds {
		if d <= Saturday {
			s.i |= 1 << d
		}
	}
}

func (s *Days) Reset(ds ...Day) {
	for _, dv := range ds {
		if dv <= Saturday {
			s.i &^= 1 << dv
		}
	}
}

var (
	EmptyWeek Week
	FullWeek  Week
)

func init() {
	for d := Monday; d <= Saturday; d++ {
		for h := TMin; h <= TMax; h++ {
			FullWeek.Set(d, h)
		}
	}
}

func (w Week) At(d Day, h Time) bool {
	return d <= Saturday && TMin <= h && h <= TMax && w.i[d]&(1<<(h-TMin)) != 0
}

func (w Week) Seq() iter.Seq2[Day, Time] {
	return func(yield func(Day, Time) bool) {
		for d := Monday; d <= Saturday; d++ {
			for h := TMin; h <= TMax; h++ {
				if w.At(d, h) && !yield(d, h) {
					return
				}
			}
		}
	}
}

func (w *Week) Set(d Day, h Time) {
	if d <= Saturday && TMin <= h && h <= TMax {
		w.i[d] |= 1 << (h - TMin)
	}
}

func (w *Week) Reset(d Day, h Time) {
	if d <= Saturday && TMin <= h && h <= TMax {
		w.i[d] &^= 1 << (h - TMin)
	}
}

func (d *Day) UnmarshalJSONFrom(dec *jsontext.Decoder) error {
	token, err := dec.ReadToken()
	if err != nil {
		return err
	}

	if token.Kind() != jsontext.KindString {
		return &json.SemanticError{JSONKind: jsontext.KindString}
	}
	str := token.String()

	day, in := dayString[str]
	if !in {
		return &json.SemanticError{Err: fmt.Errorf("%w %+q", ErrDayUnknown, str)}
	}

	*d = day
	return nil
}

func (h *Time) UnmarshalJSONFrom(dec *jsontext.Decoder) error {
	token, err := dec.ReadToken()
	if err != nil {
		return err
	}

	if token.Kind() != jsontext.KindNumber {
		return &json.SemanticError{JSONKind: jsontext.KindNumber}
	}

	num, err := token.Int()
	if err != nil {
		return &json.SemanticError{Err: ErrTimeOutOfRange}
	}

	hn, in := timeNumber[int(num)]
	if !in {
		return &json.SemanticError{Err: ErrTimeOutOfRange}
	}

	*h = hn
	return nil
}

func (d *Days) UnmarshalJSONFrom(dec *jsontext.Decoder) error {
	var dn Days

	switch dec.PeekKind() {
	case jsontext.KindBeginArray:
		dec.ReadToken()
		for {
			switch dec.PeekKind() {
			case jsontext.KindEndArray:
				dec.ReadToken()
				*d = dn
				return nil

			case jsontext.KindString:
				var day Day
				if err := day.UnmarshalJSONFrom(dec); err != nil {
					return err
				}
				dn.Set(day)

			default:
				return &json.SemanticError{JSONKind: jsontext.KindString}
			}
		}

	case jsontext.KindString:
		var day Day
		if err := day.UnmarshalJSONFrom(dec); err != nil {
			return err
		}
		dn.Set(day)

		return nil

	default:
		return &json.SemanticError{JSONKind: jsontext.KindBeginArray}
	}
}

func (w *Week) UnmarshalJSONFrom(dec *jsontext.Decoder) error {
	token, err := dec.ReadToken()
	if err != nil {
		return err
	}

	if token.Kind() != jsontext.KindBeginObject {
		return &json.SemanticError{JSONKind: jsontext.KindBeginObject}
	}

	var wn Week
	for {
		switch dec.PeekKind() {
		case jsontext.KindEndObject:
			dec.ReadToken()
			*w = wn
			return nil

		case jsontext.KindString:
			var day Day
			if err := day.UnmarshalJSONFrom(dec); err != nil {
				return err
			}

			token, err := dec.ReadToken()
			if err != nil {
				return err
			}

			if token.Kind() != jsontext.KindBeginArray {
				return &json.SemanticError{JSONKind: jsontext.KindBeginArray, GoType: timeSlice}
			}

		Times:
			for {
				switch kind := dec.PeekKind(); kind {
				case jsontext.KindEndArray:
					dec.ReadToken()
					break Times

				case jsontext.KindNumber:
					var time Time
					if err := time.UnmarshalJSONFrom(dec); err != nil {
						return err
					}
					wn.Set(day, time)

				default:
					dec.ReadToken()
					return &json.SemanticError{JSONKind: jsontext.KindNumber}
				}
			}

		default:
			return &json.SemanticError{JSONKind: jsontext.KindString}
		}
	}
}

var timeSlice = reflect.TypeFor[[]Time]()

var dayString = map[string]Day{
	"seg": Monday,
	"ter": Tuesday,
	"qua": Wednesday,
	"qui": Thursday,
	"sex": Friday,
	"sab": Saturday,
}

var timeNumber = map[int]Time{
	8: T08, 9: T09, 10: T10, 11: T11, 12: T12,
	13: T13, 14: T14, 15: T15, 16: T16, 17: T17,
	18: T18, 19: T19, 20: T20, 21: T21, 22: T22,
}
