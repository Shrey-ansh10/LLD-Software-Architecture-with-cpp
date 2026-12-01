# Trade-offs & Critical Thinking: "Hyper-Segregation" (When Does ISP Go Too Far?)

> **"Segregate interfaces by client role and cohesion — never blindly down to one method per interface."**

Just as applying the Open/Closed Principle (OCP) everywhere leads to premature abstraction, taking the Interface Segregation Principle (ISP) to an extreme leads to **Hyper-Segregation** (also known as **Interface Explosion** or **Fragmented Interfaces**).

---

## 1. The Scenario: 1-Method-Per-Interface Anti-Pattern

Suppose a developer decides that *every* method in a banking domain must live in its own separate 1-method interface:

```cpp
class IAccountIdGetter {
public:
    virtual ~IAccountIdGetter() = default;
    virtual std::string getAccountId() const = 0;
};

class IBalanceGetter {
public:
    virtual ~IBalanceGetter() = default;
    virtual double getBalance() const = 0;
};

class IDepositable {
public:
    virtual ~IDepositable() = default;
    virtual void deposit(double amount) = 0;
};

class IWithdrawable {
public:
    virtual ~IWithdrawable() = default;
    virtual void withdraw(double amount) = 0;
};
```

Now look at what happens to a simple bank transfer function:

```cpp
void transfer(
    IWithdrawable& fromWithdraw,
    IBalanceGetter& fromBalance,
    IAccountIdGetter& fromId,
    IDepositable& toDeposit,
    IAccountIdGetter& toId,
    double amount
);
```

---

## 2. The 3 Major Problems with Hyper-Segregation

### Problem 1: Broken Object Identity (A Subtle & Dangerous Bug!)
Look closely at the parameters of `transfer()` above:
* What stops a caller from accidentally passing **Alice's account** (balance: \$10,000) as `fromBalance`, and **Bob's account** (balance: \$0) as `fromWithdraw`?
  ```cpp
  transfer(bobAccount, aliceAccount, aliceAccount, charlieAccount, charlieAccount, 5000);
  ```
* **Nothing!** Because `fromWithdraw`, `fromBalance`, and `fromId` are three separate interface references, **the compiler cannot enforce that all three parameters refer to the same physical bank account object!**
* Splitting cohesive methods of a single entity into separate parameters destroys **object identity** and breaks class invariants.

### Problem 2: Client Signature Bloat & Call-Site Noise
* To transfer money normally between two accounts, the caller is forced to pass the exact same object multiple times:
  ```cpp
  transfer(aliceSaving, aliceSaving, aliceSaving, bobSaving, bobSaving, 500.0);
  ```
* If a service class uses constructor injection, its constructor explodes from taking 2 dependencies to taking 10+ fragmented references.

### Problem 3: Loss of Domain Meaning (Fragmentation)
* An interface should represent a meaningful **Domain Role or Capability** (`IPrinter`, `ISwitchable`, `IContentModerator`), not an isolated getter or setter (`IAccountIdGetter`).
* Having 50 single-method interfaces makes the codebase harder to read, navigate, and maintain than a few well-designed role interfaces.

---

## 3. How to Find the Sweet Spot: The 3 Golden Rules of ISP

> **Core Principle**: ISP does **NOT** say *"An interface should only have one method."*  
> ISP says: *"Clients should not be forced to depend upon interfaces that they do not use."*

To decide whether 2 or 3 methods belong **together in one interface** or in **separate interfaces**, apply these 3 rules:

---

### Rule 1: Method Cohesion ("Methods That Always Travel Together Stay Together")

Ask yourself two questions:
1. *"Can any realistic implementer support Method A without also supporting Method B?"*
2. *"Does any client role meaningfully use Method A without Method B?"*

* **Example 1 — `ISwitchable` (`SmartHomeIoTHub`)**:
  ```cpp
  class ISwitchable {
  public:
      virtual ~ISwitchable() = default;
      virtual void turnOn() = 0;
      virtual void turnOff() = 0;
  };
  ```
  Why not split this into `ITurnOnable` and `ITurnOffable`? Because **no switchable device can turn on without being able to turn off**, and any power controller needs both. They have 100% cohesion.
* **Example 2 — `ILockable`**:
  `lock()` and `unlock()` always belong together in one interface.
* **Example 3 — Core Bank Account**:
  Every bank account in existence has an ID, has a balance, and accepts deposits (`getAccountId()`, `getBalance()`, `deposit()`). Separating them serves no purpose.

---

### Rule 2: Group by Client Actor / Role (Not by Method Count)

Ask yourself: **"Who are the distinct client modules calling this object, and what set of methods does each client role use?"**

* In the **Video Streaming Platform (`Problem 2`)**, `IContentModerator` had two methods:
  ```cpp
  class IContentModerator {
  public:
      virtual ~IContentModerator() = default;
      virtual void banVideo(const std::string& videoId) = 0;
      virtual void purgeDatabaseCache() = 0;
  };
  ```
* Even though it has 2 methods, both belong to the **exact same client actor** (`AdminConsole`) and are implemented by the **exact same server** (`MainVideoServer`). There is no reason to split them unless a new client role appears that only needs one of them.

---

### Rule 3: Use Interface Inheritance for Capability Tiers

When all domain objects share a core foundation (e.g., all bank accounts have an ID, balance, and deposit) and a subset of objects add extra capabilities (e.g., withdrawals), use **Interface Inheritance**:

```
                +-------------------------------------+
                |             «interface»             |
                |              IAccount               |
                +-------------------------------------+
                | + getAccountId(): string            |
                | + getBalance(): double              |
                | + deposit(amount: double): void     |
                +-------------------------------------+
                                   ▲
                                   │
         ┌─────────────────────────┴─────────────────────────┐
         │ (implements directly)                             │ (extends interface)
+------------------------+                 +-------------------------------------+
|  FixedDepositAccount   |                 |             «interface»             |
| (Cannot withdraw early)|                 |        IWithdrawableAccount         |
+------------------------+                 +-------------------------------------+
                                           | + withdraw(amount: double): void    |
                                           +-------------------------------------+
                                                              ▲
                                                              │ (implements)
                                                    +-------------------+
                                                    |  SavingsAccount   |
                                                    |  CurrentAccount   |
                                                    +-------------------+
```

#### Clean C++ Implementation of the Sweet Spot:

```cpp
// 1. Cohesive Base Interface (Supported by 100% of accounts)
class IAccount {
public:
    virtual ~IAccount() = default;
    virtual std::string getAccountId() const = 0;
    virtual double getBalance() const = 0;
    virtual void deposit(double amount) = 0;
};

// 2. Extended Role Interface (Inherits IAccount + adds withdraw)
class IWithdrawableAccount : public IAccount {
public:
    virtual void withdraw(double amount) = 0;
};

// 3. Clean, Safe Client Function
void transfer(IWithdrawableAccount& fromAccount, IAccount& toAccount, double amount) {
    if (fromAccount.getBalance() >= amount) {
        fromAccount.withdraw(amount);
        toAccount.deposit(amount);
    }
}
```

#### Why This Solution Wins on Every Front:
1. **Preserves Object Identity**: `fromAccount` is guaranteed to be a **single object** that provides `getAccountId()`, `getBalance()`, and `withdraw()`.
2. **Clean Call Site**: `transfer(aliceSavings, bobFixedDeposit, 500.0);` — only 2 account arguments instead of 5!
3. **100% ISP & LSP Compliant**:
   * You **can** transfer money *into* a `FixedDepositAccount` (`toAccount` only requires `IAccount&`).
   * You **cannot** transfer money *out of* a `FixedDepositAccount` (`fromAccount` requires `IWithdrawableAccount&` — caught at **compile time**!).
