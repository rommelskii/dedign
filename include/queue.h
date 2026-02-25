#include <order.h>

#define BUFFER_SIZE 16

class Queue
{
private:
  unsigned char front, back;
  unsigned char count;
  unsigned char size;
  Order *arr;

public:
  Queue()
  {
    front = back = -1;
    size = BUFFER_SIZE;
    arr = new Order[BUFFER_SIZE];
    count = 0;
  }
  unsigned char isEmpty()
  {
    return (front == -1);
  }
  void enqueue(Order order)
  {
    if ((front == 0 && back == size - 1) || ((back + 1) % size == front))
    {
      return;
    }
    else if (front == -1) /* Insert First Element */
    {
      front = back = 0;
      arr[back] = order;
    }

    else if (back == size - 1 && front != 0)
    {
      back = 0;
      arr[back] = order;
    }

    else
    {
      back++;
      arr[back] = order;
    }
    count++;
  }
  Order dequeue()
  {
    if (front == -1) return Order();

    Order data = arr[front];
    arr[front] = Order();
    if (front == back)
    {
      front = -1;
      back = -1;
    }
    else if (front == size - 1) front = 0;
    else front++;

    count--;
    return data;
  }
  Order getFront(){
    if(front == -1) return Order();
    return arr[front];
  }
  Order getBack(){
    if(back == -1) return Order();
    return arr[back];
  }

  unsigned char getSize(){
    return count;
  }
};


/*
struct Node{
    Order order;
    Node* next;
};

class Buffer {
  Node *base;
  Node *curr;
  unsigned char size;
public:
  Buffer() {
    this->base = NULL;
    this->curr = this->base;
    size = 0;
  }

  bool bufEmpty() {
    return (this->size == 0);
  }

  void addItem(Order item) {
    if (this->size == BUFFER_SIZE); //case 1: buffer is full; do nothing
    else if (this->size == 0) { //case 2: buffer is empty; curr = base
      this->base = new Node();
      this->base->order = item;
      this->curr = this->base;
      this->size++;
    }
    else { //case 3: buffer is nonempty with nonzero size; move curr to newNode
      Node *newNode = new Node();
      newNode->order = item;
      newNode->next = NULL;

      this->curr->next = newNode;
      this->curr = newNode;

      this->size++;
    }
  }

  void deleteItem(int index) {
  if (bufEmpty() || index > 3); //case 1: empty buffer or index > 3
    else {
      Node *deleteNode;
      if (this->size == 1) { //case 2: buffer contains only 1 item left; set base and curr to NULL and delete last item
        deleteNode = this->base;
        this->base = NULL;
        this->curr = this->base;

        delete deleteNode;

        this->size = 0;
      }
      else { //case 3: buffer contains more than 1 item
        Node *iterator = this->base;

        int i = 0;
        while (i != index - 1) { //iterate just before target node to be deleted
          iterator = iterator->next;
          i++;
          Serial.println(i);

        }

        deleteNode = iterator->next; //set deleteNode to the target
        iterator->next = iterator->next->next; //create a link over the node to be deleted

        delete deleteNode;
        this->size--;
      }
    }

    if (bufEmpty())
        return INT_MIN;
    int item = queue->array[queue->front];
    queue->front = (queue->front + 1)
                   % queue->capacity;
    queue->size = queue->size - 1;
    return item;
  }
  unsigned char getSize() {
    return this->size;
  }
    Order showHead() {
        if (!bufEmpty()) return this->base->order;
        return (Order){};
    }
};

*/