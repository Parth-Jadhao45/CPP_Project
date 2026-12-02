#ifndef USER_H
#define USER_H

#include <string>
#include <vector>

/**
 * Abstract Base Class: User
 * Demonstrates Encapsulation, Inheritance, and Polymorphism.
 * Represents any participant in the Employee Management System (Head, Manager, Employee).
 */
class User {
protected:
    std::string id;
    std::string name;
    std::string email;
    std::string password;
    std::string role;         // "Head", "Manager", or "Employee"
    std::string department;
    std::string designation;
    double salary;

    // Shared JSON helper used by derived classes
    std::string buildBaseJSONFields(bool includeSalary) const;

public:
    User();
    User(const std::string& id,
         const std::string& name,
         const std::string& email,
         const std::string& password,
         const std::string& role,
         const std::string& department,
         const std::string& designation,
         double salary);

    virtual ~User() = default;

    // Getters
    std::string getId() const;
    std::string getName() const;
    std::string getEmail() const;
    std::string getPassword() const;
    std::string getRole() const;
    std::string getDepartment() const;
    std::string getDesignation() const;
    double getSalary() const;

    // Setters
    void setId(const std::string& id);
    void setName(const std::string& name);
    void setEmail(const std::string& email);
    void setPassword(const std::string& password);
    void setRole(const std::string& role);
    void setDepartment(const std::string& department);
    void setDesignation(const std::string& designation);
    void setSalary(double salary);

    // Pure virtual methods enforcing Role-Based Access Control (RBAC) via Polymorphism
    virtual std::vector<std::string> getPermissions() const = 0;
    virtual bool canViewUser(const User& target) const = 0;
    virtual bool canViewSalaryOf(const User& target) const = 0;

    // Virtual JSON serializer (never exposes password; masks salary when includeSalary is false)
    virtual std::string toJSON(bool includeSalary = false) const;

    // CSV serialization helper for file persistence
    std::string toCSV() const;

    // Utility helpers for JSON & CSV escaping
    static std::string escapeJSON(const std::string& input);
    static std::string escapeCSV(const std::string& input);
};

/**
 * Derived Class: Head
 * Top-level executive with full visibility across all Managers & Employees (including all salaries).
 */
class Head : public User {
public:
    Head();
    Head(const std::string& id,
         const std::string& name,
         const std::string& email,
         const std::string& password,
         const std::string& department,
         const std::string& designation,
         double salary);

    std::vector<std::string> getPermissions() const override;
    bool canViewUser(const User& target) const override;
    bool canViewSalaryOf(const User& target) const override;
    std::string toJSON(bool includeSalary = false) const override;
};

/**
 * Derived Class: Manager
 * Mid-level supervisor: views peer Managers & Employees, sees Employee salaries ONLY,
 * adds/removes Employees, receives Head tasks, delegates to Employees, and verifies completed work.
 */
class Manager : public User {
public:
    Manager();
    Manager(const std::string& id,
            const std::string& name,
            const std::string& email,
            const std::string& password,
            const std::string& department,
            const std::string& designation,
            double salary);

    std::vector<std::string> getPermissions() const override;
    bool canViewUser(const User& target) const override;
    bool canViewSalaryOf(const User& target) const override;
    std::string toJSON(bool includeSalary = false) const override;
};

/**
 * Derived Class: Employee
 * Individual contributor: views peer Employees only (no salaries), updates assigned task progress,
 * and marks tasks as "Submitted by Employee" for Manager review.
 */
class Employee : public User {
public:
    Employee();
    Employee(const std::string& id,
             const std::string& name,
             const std::string& email,
             const std::string& password,
             const std::string& department,
             const std::string& designation,
             double salary);

    std::vector<std::string> getPermissions() const override;
    bool canViewUser(const User& target) const override;
    bool canViewSalaryOf(const User& target) const override;
    std::string toJSON(bool includeSalary = false) const override;
};

#endif // USER_H
