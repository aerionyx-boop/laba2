package structs

type LevelSearchTree struct {
	root *treeNode
}

type treeNode struct {
	key         int64
	left, right *treeNode
}

func (t *LevelSearchTree) Insert(key int64) {
	link := &t.root
	for *link != nil {
		node := *link
		if key < node.key {
			link = &node.left
		} else if key > node.key {
			link = &node.right
		} else {
			return
		}
	}
	*link = &treeNode{key: key}
}

func (t *LevelSearchTree) RightView() []int64 {
	var result []int64
	var level, next []*treeNode
	if t.root != nil {
		level = append(level, t.root)
	}
	for len(level) > 0 {
		result = append(result, level[len(level)-1].key)
		next = next[:0]
		for _, node := range level {
			if node.left != nil {
				next = append(next, node.left)
			}
			if node.right != nil {
				next = append(next, node.right)
			}
		}
		level, next = next, level
	}
	return result
}
