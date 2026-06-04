#include <vector>
#include <memory>
#include <iostream>

/**
 * @class GarbageCollector
 * @brief Manages all memory of objects created through
 * its interface
*/
class GarbageCollector
{
   public:

      /** @brief Prevent Copy */
      GarbageCollector(const GarbageCollector &) = delete;

      /** @brief Prevent Assignment */
      GarbageCollector& operator=(const GarbageCollector &) = delete;

   private:

      class GarbageCollectorRoot
      {
         public:

            /**
             * @brief Ctr
             * @param aPointer is a void*
            */
            GarbageCollectorRoot(void *aPointer) : mPointer{ aPointer } {}

            /** @brief Prevent Copy */
            GarbageCollectorRoot(const GarbageCollectorRoot &) = delete;

            /** @brief Prevent Assignment */
            GarbageCollectorRoot& operator=(const GarbageCollectorRoot &) = delete;

            /** @brief Pure virtual destroy method */
            virtual void destroy(void *) const noexcept = 0;

            /** @brief Default destructor */
            virtual ~GarbageCollectorRoot() = default;

            /**
             * @brief Getter method for mPointer
             * @return void*
            */
            void *get() const noexcept
            {
               return mPointer;
            }

         private:

            /** @brief Pointer to managed object */
            void *mPointer;
      };

      /**
       * @brief Template Node class which inherits from Root
       * @details Manages memory of Type object
      */
      template<class Type>
      class GarbageCollectorNode : public GarbageCollectorRoot
      {
         public:

            /**
             * @brief Ctr, constructs an object of Type and stores it in GarbageCollectorRoot
             * @tparam Args are constructor argument types
             * @param args are forwarded to Type's constructor
            */
            template <class ... Args>
            GarbageCollectorNode(Args &&... args) :
               GarbageCollectorRoot(new Type(std::forward<Args>(args)...))
            {}

            /**
             * @brief Destructor, calls destroy with Base class get() to obtain void*
            */
            ~GarbageCollectorNode()
            {
               destroy(this->get());
            }

         private:

            /**
             * @brief Converts void* to Type* and deletes it
             * @param aPointer is a void*
            */
            void destroy(void *aPointer) const noexcept override
            {
               delete static_cast<Type*>(aPointer);
            }
      };

      /** @brief Holds all garbage collector root pointers */
      std::vector<std::unique_ptr<GarbageCollectorRoot>> mRoots;

      /** @brief Default ctr */
      GarbageCollector() = default;

      /**
       * @brief Gets the GarbageCollector singleton
       * @return Reference to the single GarbageCollector instance
      */
      static GarbageCollector &get()
      {
         static GarbageCollector kGC;
         return kGC;
      }

      /**
       * @brief Adds a new object to the garbage collector
       * @details Creates a GarbageCollectorNode<Type>, stores it in mRoots,
       * and returns a pointer to the underlying Type object
       *
       * @tparam Type is the type of object to create
       * @tparam Args are constructor argument types
       * @param args are forwarded to Type's constructor
       * @return Pointer to newly created Type object
      */
      template <class Type, class ... Args>
      Type *addRoot(Args &&... args)
      {
         auto tNode =
            std::make_unique<GarbageCollectorNode<Type>>(
               std::forward<Args>(args)...);

         Type *tPointer =
            static_cast<Type*>(tNode->get());

         mRoots.emplace_back(std::move(tNode));

         return tPointer;
      }

      /**
       * @brief Allows GarbageCollectorNew to access private members
      */
      template <class Type, class ... Args>
      friend Type *GarbageCollectorNew(Args &&... args);
};

/**
 * @brief Creates an object managed by the GarbageCollector
 * @details The returned object will be destroyed when the GarbageCollector
 * singleton is destroyed
 *
 * @tparam Type is the type of object to create
 * @tparam Args are constructor argument types
 * @param args are forwarded to Type's constructor
 * @return Pointer to newly created Type object
*/
template <class Type, class ... Args>
Type *GarbageCollectorNew(Args &&... args)
{
   return GarbageCollector::get().addRoot<Type>(
      std::forward<Args>(args)...);
}

struct NamedThing 
{
   const char *mName;
   NamedThing(const char *mName) : mName{ mName } 
   {
      std::cout << "ctor\n" << mName << std::endl;
   }
   ~NamedThing() 
   {
      std::cout << "dtor\n" << mName << std::endl;
   }
};

void g() {
   NamedThing *t1 = GarbageCollectorNew<NamedThing>("hi");
   NamedThing *t2 = GarbageCollectorNew<NamedThing>("there");
}

auto h() {
   struct X 
   {
      int m() const { return 123; }
   };
   return GarbageCollectorNew<X>();
}

auto f() {
   g();
   return h();
}

int main() {
   std::cout << "Pre\n";
   std::cout <<  f()->m();
   std::cout << "Post\n";
   return 0;
}
