class Order {
  public:
  unsigned id: 4;
  unsigned page: 4;
  unsigned size: 2;
  unsigned addon: 2;
  unsigned amount: 4;

  Order() {
    this->id = 15;
    this->page = 15;
    this->size = 3;
    this->addon = 3;
    this->amount = 15;
  }



};