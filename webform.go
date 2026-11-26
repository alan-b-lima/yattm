package yattm

import (
	"cmp"
	"encoding/json/jsontext"
	"encoding/json/v2"
	"slices"
)

type (
	WebForm struct {
		Profs    []Prof    `json:"docentes"`
		Subjects []Subject `json:"disciplinas"`
		Courses  []Course  `json:"cursos"`
	}

	Prof struct {
		P     int    `json:"-"`
		Email string `json:"-"`
		Name  string `json:"nome"`
		Pref  Days   `json:"pref"`
	}

	Subject struct {
		I        int     `json:"-"`
		Code     string  `json:"-"`
		Name     string  `json:"nome"`
		Workload int     `json:"ch"`
		Classes  []Class `json:"turmas"`
	}

	Class struct {
		M     int    `json:"-"`
		Prof  string `json:"docente"`
		Split bool   `json:"divide"`
		Alloc Week   `json:"alocado"`
	}

	Course struct {
		C      int        `json:"-"`
		Abbrev string     `json:"-"`
		Allow  Week       `json:"grade"`
		Pref   Week       `json:"pref"`
		Sems   [][]string `json:"semestres"`
	}
)

func (w WebForm) Canonize() {
	var (
		profs    = w.Profs
		subjects = w.Subjects
		courses  = w.Courses
	)

	slices.SortFunc(profs, func(a, b Prof) int { return cmp.Compare(a.Email, b.Email) })
	slices.SortFunc(courses, func(a, b Course) int { return cmp.Compare(a.Abbrev, b.Abbrev) })

	for p := range profs {
		profs[p].P = p
	}
	var m int
	for i := range subjects {
		subjects[i].I = i
		for j := range subjects[i].Classes {
			subjects[i].Classes[j].M = m
			m++
		}
	}
	for c := range courses {
		courses[c].C = c
		if courses[c].Allow == EmptyWeek {
			courses[c].Allow = FullWeek
		}
	}
}

func (w *WebForm) UnmarshalJSONFrom(dec *jsontext.Decoder) error {
	f := struct {
		Profs    slice[Prof]    `json:"docentes"`
		Subjects slice[Subject] `json:"disciplinas"`
		Courses  slice[Course]  `json:"cursos"`
	}{
		Profs:    slice[Prof]{key: func(s string, j *Prof) { j.Email = s }},
		Subjects: slice[Subject]{key: func(s string, j *Subject) { j.Code = s }},
		Courses:  slice[Course]{key: func(s string, j *Course) { j.Abbrev = s }},
	}

	if err := json.UnmarshalDecode(dec, &f); err != nil {
		return err
	}

	wn := WebForm{
		Profs:    f.Profs.elems,
		Subjects: f.Subjects.elems,
		Courses:  f.Courses.elems,
	}
	wn.Canonize()

	*w = wn
	return nil
}

type slice[T any] struct {
	elems []T
	key   func(string, *T)
}

func (s *slice[T]) UnmarshalJSONFrom(dec *jsontext.Decoder) error {
	token, err := dec.ReadToken()
	if err != nil {
		return err
	}

	if token.Kind() != jsontext.KindBeginObject {
		return &json.SemanticError{JSONKind: jsontext.KindBeginObject}
	}

	var ts []T
	proc := s.key

	for {
		token, err := dec.ReadToken()
		if err != nil {
			return err
		}

		switch token.Kind() {
		case jsontext.KindEndObject:
			s.elems = ts
			return nil

		case jsontext.KindString:
			key := token.String()

			var t T
			if err := json.UnmarshalDecode(dec, &t); err != nil {
				return err
			}

			proc(key, &t)
			ts = append(ts, t)

		default:
			return &json.SemanticError{JSONKind: jsontext.KindString}
		}
	}
}
