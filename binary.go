package yattm

import (
	"encoding/binary"
	"errors"
	"fmt"
	"unsafe"
)

const (
	MaxProfs   = 1023
	MaxClasses = 1023
	MaxPPCs    = 127
	MaxSems    = 15
	MaxDays    = 6
	MaxTimes   = 15
)

// BinForm is the binary format specifically tailored to be easy to parse in
// C++, in a high-level view, it is solely a set of integers and binary
// matrices.
//
// BinForm holds the entire information necessary for the solver and it's
// stripped of all textual information.
//
// BinForm addresses six kinds of entities: Professors, Classes, course
// pedagogical plans (PPCs), Semesters, Days and Times. The Num* methods report
// how many of each kind of those entities there are
//
// The numbers in [0, Num<entity>()) are handles for the specific entity, those
// handle ought to be used as indexes in the defined matrices.
//
// The nature of matrices (their image) is either binary, they yield truth
// values (booleans), or integer, they yield bytes. The dimensions are given in
// terms of entities, for their handles will index into them.
//
// The matrices are defined as follows:
//
//   - Workload:        Class                -> byte.
//   - DivTarget:       Class                -> bool.
//   - PreAllocated:    Class, Day, Time     -> bool.
//   - SlotAllowed:     PPC, Day, Time       -> bool.
//   - OfPPCSemester:   PPC, Semester, Class -> bool.
//   - ProfLectures:    Prof, Class          -> bool.
//   - ProfPref:        Prof, Day            -> bool.
//   - SlotPref:        PPC, Day, Time       -> bool.
//
// The binary format divided into two parts, the header and the body, the
// header is fixed size and the body size can be determined by the header.
//
// The header is 32 bytes, layed out as follows, in terms of bytes:
//
//	//  0                   1                   2                   3
//	//  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
//	// +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
//	// |  Magic  | Ver | | | P | M |C|S|D|H|t|        Reserved         |
//	// +-+-+-+-+-+-+-+-+ | +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
//	//             +---+ | +--+
//	//             |Flags|Crit|
//	//             +-----+----+
//
// Each field means:
//
//   - Magic: is the magic string "YATTM", 5 bytes.
//   - Ver: (3 bytes) is the version in Major|Minor|Patch format, Major=0, 3 bytes.
//   - Flags: is a bitset with information about the model, described in the
//     next section, 1 byte.
//   - Crit: is the number of criteria used by the model, 1 byte.
//   - P: is the number of professors, 2 bytes in little endian order.
//   - M: is the number of classes, 2 bytes in little endian order.
//   - C: is the number of PPCs, 1 byte.
//   - S: is the number of semesters, 1 byte.
//   - D: is the number of days, 1 byte.
//   - H: is the number of time slots, 1 byte.
//   - t: is the starting of allowed time, 1 byte.
//   - Reserved: is reserved for future use, 13 bytes.
//
// The flags are 1 byte, layed out as follows, in terms of bits:
//
//	//  0  1  2  3  4  5  6  7  8
//	// +--+--+--+--+--+--+--+--+--+
//	// |fI|fO|      Reserved      |
//	// +--+--+--+--+--+--+--+--+--+
//
// Each field means:
//
//   - fI: asserts input file, mutally exclusive with fO.
//   - fO: asserts output file, mutally exclusive with fI.
//   - Reserved: is reserved for future use, 6 bits.
//
// The body is layed out in the following order, in a bit packed manner, each
// matrix with its respective size.
//
//   - Workload:       8 * M bits
//   - Split:          M bits
//   - PreAllocated:   M * D * H bits
//   - SlotAllowed:    C * D * H bits
//   - InPPCSemester:  C * S * M bits
//   - ProfLectures:   P * M bits
//   - ProfPreference: P * D bits
//   - SlotPreference: C * D * H bits
//
// Where P, M, C, S, D, and H are the same as in the header, to be safe, the
// arguments should upscaled to at least 32 bits before calculating body sizes,
// as the maximum well-formed body size is 5112819, representable with 23 bits.
type BinForm struct {
	// num* fields are sized unsigned integers, their size is explicit in the
	// struct. The values of the num* fields are use the determine the binary
	// size (number of bits) in the matrices.
	numProf  uint16
	numClass uint16
	numPPC   uint8
	numSem   uint8
	numDay   uint8
	numTime  uint8

	minTime uint8

	// mat* fields are bit-offset relative pointers to the rep byte slice. All
	// matrices are dense, which is known to be wasteful compared to and sparse
	// representation in some cases, but it makes transport and indexing much
	// easier.
	//
	// All mat* fields are bound to the num* fields, which means they are fully
	// determinable by them, they exists to ease calculation internally and are
	// not to be transported.
	matWorkload       uint32
	matSplit          uint32
	matPreAllocated   uint32
	matSlotAllowed    uint32
	matInPPCSemester  uint32
	matProfLectures   uint32
	matProfPreference uint32
	matSlotPreference uint32

	// repr field in the byte slice used to store all the matrices' contents,
	// it is used as if bit-addressable.
	repr []byte
}

type flag = int8

const (
	isInput flag = 1 << iota
	isOutput
)

var ErrTooMany = errors.New("too large")

func (b *BinForm) Init(w *WebForm) error {
	var (
		numProf  = len(w.Profs)
		numClass int
		numPPC   = len(w.Courses)
		numSem   int

		numDay     = int(Saturday) - int(Monday) + 1
		includeSat bool

		numTime int
		minTime = TMax
		maxTime = TMin
	)

	for _, subject := range w.Subjects {
		numClass += len(subject.Classes)
		for _, class := range subject.Classes {
			for d, h := range class.Alloc.Seq() {
				minTime = min(minTime, h)
				maxTime = max(maxTime, h)
				includeSat = includeSat || d == Saturday
			}
		}
	}
	for _, course := range w.Courses {
		numSem = max(numSem, len(course.Sems))
		for d, h := range course.Allow.Seq() {
			minTime = min(minTime, h)
			maxTime = max(maxTime, h)
			includeSat = includeSat || d == Saturday
		}
	}

	if !includeSat {
		numDay--
	}
	numTime = int(maxTime - minTime + 1)

	switch {
	case numProf > MaxProfs:
		return fmt.Errorf("%w professors", ErrTooMany)
	case numClass > MaxClasses:
		return fmt.Errorf("%w classes", ErrTooMany)
	case numPPC > MaxPPCs:
		return fmt.Errorf("%w PPCs", ErrTooMany)
	case numSem > MaxSems:
		return fmt.Errorf("%w semesters", ErrTooMany)
	case numDay > MaxDays:
		return fmt.Errorf("%w days", ErrTooMany)
	case numTime > MaxTimes:
		return fmt.Errorf("%w times", ErrTooMany)
	}

	var (
		szWorkload      = uint32(numClass * 8)
		szDivide        = uint32(numClass)
		szPreAlloc      = uint32(numClass * numDay * numTime)
		szSlotAllowed   = uint32(numPPC * numDay * numTime)
		szOfPPCSemester = uint32(numPPC * numSem * numClass)
		szProfLectures  = uint32(numProf * numClass)
		szProfPref      = uint32(numProf * numDay)
		szSlotPref      = uint32(numPPC * numDay * numTime)
	)

	var (
		offsetWorkload      = uint32(0)
		offsetDivide        = offsetWorkload + szWorkload
		offsetPreAlloc      = offsetDivide + szDivide
		offsetSlotAllowed   = offsetPreAlloc + szPreAlloc
		offsetOfPPCSemester = offsetSlotAllowed + szSlotAllowed
		offsetProfLectures  = offsetOfPPCSemester + szOfPPCSemester
		offsetProfPref      = offsetProfLectures + szProfLectures
		offsetSlotPref      = offsetProfPref + szProfPref
		offsetEnd           = offsetSlotPref + szSlotPref
	)

	bn := BinForm{
		numProf:           uint16(numProf),
		numClass:          uint16(numClass),
		numPPC:            uint8(numPPC),
		numSem:            uint8(numSem),
		numDay:            uint8(numDay),
		numTime:           uint8(numTime),
		minTime:           uint8(minTime),
		matWorkload:       offsetWorkload,
		matSplit:          offsetDivide,
		matPreAllocated:   offsetPreAlloc,
		matSlotAllowed:    offsetSlotAllowed,
		matInPPCSemester:  offsetOfPPCSemester,
		matProfLectures:   offsetProfLectures,
		matProfPreference: offsetProfPref,
		matSlotPreference: offsetSlotPref,
		repr:              make([]byte, (offsetEnd-1)/8+1),
	}

	var (
		profs    = make(map[string]int, len(w.Profs))
		subjects = make(map[string]int, len(w.Subjects))
	)

	for _, prof := range w.Profs {
		profs[prof.Email] = prof.P
	}
	for i, subject := range w.Subjects {
		subjects[subject.Code] = i
	}

	for _, subject := range w.Subjects {
		for _, class := range subject.Classes {
			m := class.M

			for d, h := range class.Alloc.Seq() {
				bn.setPreAllocated(m, int(d), int(h-minTime))
			}
			if class.Split {
				bn.setSplit(m)
			}
			bn.setWorkload(m, uint8(subject.Workload))

			if class.Prof != "" {
				p, in := profs[class.Prof]
				if !in {
					return fmt.Errorf("professor %+q of subject %+q does not exists", class.Prof, subject.Code)
				}
				bn.setProfLectures(p, m)
			}
		}
	}

	for _, course := range w.Courses {
		c := course.C

		for s, sem := range course.Sems {
			for _, code := range sem {
				subject, in := subjects[code]
				if !in {
					return fmt.Errorf("subject %+q does not exist", code)
				}

				for _, class := range w.Subjects[subject].Classes {
					bn.setInPPCSemester(c, s, class.M)
				}
			}
		}
		for d, h := range course.Allow.Seq() {
			bn.setSlotAllowed(c, int(d), int(h-minTime))
		}
		for d, h := range course.Pref.Seq() {
			if course.Allow.At(d, h) {
				bn.setSlotPreference(c, int(d), int(h-minTime))
			}
		}
	}

	for _, prof := range w.Profs {
		p := prof.P

		for d := range prof.Pref.Seq() {
			if includeSat || d != Saturday {
				bn.setProfPreference(p, int(d))
			}
		}
	}

	*b = bn
	return nil
}

func (b BinForm) AppendBinary(p []byte) ([]byte, error) {
	type Header struct {
		Magic    [5]uint8
		Ver      [3]uint8
		Flags    flag
		Crit     uint8
		P        uint16
		M        uint16
		C        uint8
		S        uint8
		D        uint8
		H        uint8
		t        uint8
		Reserved [13]uint8
	}

	if unsafe.Sizeof(Header{}) != 32 {
		panic("assert: size of header != 32")
	}
	if len(Name) != 5 {
		panic("assert: length of magic name != 5")
	}

	h := Header{
		Magic: [5]uint8([]byte(Name)),
		Ver:   [3]uint8{Major, Minor, Patch},
		Flags: isInput,
		P:     b.numProf,
		M:     b.numClass,
		C:     b.numPPC,
		S:     b.numSem,
		D:     b.numDay,
		H:     b.numTime,
		t:     b.minTime,
	}

	p, err := binary.Append(p, binary.LittleEndian, h)
	if err != nil {
		return nil, err
	}

	p = append(p, b.repr...)
	return p, nil
}

func (b BinForm) MarshalBinary() ([]byte, error) {
	return b.AppendBinary(nil)
}

func (b *BinForm) setWorkload(class int, val uint8) {
	b.repr[int(b.matWorkload)+class] = val
}

func (b *BinForm) setSplit(class int) {
	setbit(
		b.repr,
		int(b.matSplit)+
			class,
	)
}

func (b *BinForm) setPreAllocated(class, day, time int) {
	setbit(
		b.repr,
		int(b.matPreAllocated)+
			class*int(b.numDay)*int(b.numTime)+
			day*int(b.numTime)+
			time,
	)
}

func (b *BinForm) setSlotAllowed(ppc, day, time int) {
	setbit(
		b.repr,
		int(b.matSlotAllowed)+
			ppc*int(b.numDay)*int(b.numTime)+
			day*int(b.numTime)+
			time,
	)
}

func (b *BinForm) setInPPCSemester(ppc, sem, class int) {
	setbit(
		b.repr,
		int(b.matInPPCSemester)+
			ppc*int(b.numSem)*int(b.numClass)+
			sem*int(b.numClass)+
			class,
	)
}

func (b *BinForm) setProfLectures(prof, class int) {
	setbit(
		b.repr,
		int(b.matProfLectures)+
			prof*int(b.numClass)+
			class,
	)
}

func (b *BinForm) setProfPreference(prof, day int) {
	setbit(
		b.repr,
		int(b.matProfPreference)+
			prof*int(b.numDay)+
			day,
	)
}

func (b *BinForm) setSlotPreference(ppc, day, time int) {
	setbit(
		b.repr,
		int(b.matSlotPreference)+
			ppc*int(b.numDay)*int(b.numTime)+
			day*int(b.numTime)+
			time,
	)
}

func setbit(bitmap []byte, offset int) {
	bit := byte(1) << (offset & 7)
	byte := offset / 8
	bitmap[byte] |= bit
}
