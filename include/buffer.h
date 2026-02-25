#ifndef BUFFER_H
#define BUFFER_H

#define MAX_BUFFER_SIZE 15

struct bufNode {
  Order order;
  bufNode* next;
};

class Buffer {
  bufNode *base;
  bufNode *curr;
  int size;
  public:
    Buffer() {
      this->base = NULL;
      this->curr = NULL;
      this->size = 0;
    }

    void addItem(Order o) {
      bufNode *newNode = new bufNode();
      newNode->order = o;
      newNode->next = NULL;

      switch(this->size) {
        case MAX_BUFFER_SIZE:
          break;
        case 0:
          this->base = newNode;
          this->curr = this->base;
          this->size++;
          break;
        default:
          this->curr->next = newNode;
          this->curr = newNode;
          this->size++;
          break;
      }
    }

    void deleteItem(int index) {
      bufNode *deleteNode;

      switch(this->size) {
        case 0:
          break;
        case 1:
          deleteNode = this->base;
          this->base = NULL;
          this->curr = this->base;
          delete deleteNode;
          this->size--;
          break;
        default:
          if (index == 0) {
            deleteNode = this->base;
            this->base = this->base->next;
            delete deleteNode;
            this->size--;
            break;
          } else {
            bufNode *iterator = this->base;
            int i = 0;
            while (i < index - 2) {
              iterator = iterator->next;
              i++;
            }
            deleteNode = iterator->next;
            iterator->next = iterator->next->next;
            delete deleteNode;
            this->size--;
            break;
          }
      }
    }

    int getSize() { return this->size; }

    Order getItem(int index) {
      bufNode *iterator = this->base;
      int i = 0;

      if (this->size == 0 || index >= this->size) {
        return Order();
      }
      else {
        while (i < index) {
          iterator = iterator->next;
          i++;
        }

        return iterator->order;
      }
    }
};


#endif
